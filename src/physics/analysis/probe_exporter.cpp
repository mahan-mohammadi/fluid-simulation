#include "physics/analysis/probe_exporter.hpp"
#include "core/logger.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>

namespace aqua {

namespace {
constexpr f32 kEps = 1e-6f;
} // namespace

ProbeReading sample_point_probe(const ParticleSystem& particles,
                                const PointProbe& probe) noexcept {
    ProbeReading reading{};
    reading.position = probe.position;

    const f32 r = std::max(probe.radius, 1e-4f);
    const f32 r2 = r * r;
    const auto& list = particles.particles();
    if (list.empty()) {
        return reading;
    }

    f32 w_sum = 0.0f;
    Vec3 vel_sum{0.0f};
    f32 pres_sum = 0.0f;
    f32 dens_sum = 0.0f;
    f32 ke_sum = 0.0f;
    Vec3 vort_sum{0.0f};

    f32 nearest_d2 = 1e30f;
    usize nearest_idx = 0;

    for (usize i = 0; i < list.size(); ++i) {
        const auto& p = list[i];
        const Vec3 diff = Vec3{p.position} - probe.position;
        const f32 d2 = glm::dot(diff, diff);
        if (d2 < nearest_d2) {
            nearest_d2 = d2;
            nearest_idx = i;
        }
        if (d2 > r2) continue;

        const f32 w = 1.0f / (std::sqrt(d2) + 1e-3f);
        const Vec3 v{p.velocity};
        const f32 inv_m = p.position.w;
        const f32 m = (inv_m > kEps) ? (1.0f / inv_m) : 0.0f;

        w_sum += w;
        vel_sum += w * v;
        pres_sum += w * p.state.y;
        dens_sum += w * p.state.x;
        ke_sum += w * (0.5f * m * glm::dot(v, v));
        // Approximate local vorticity contribution via r x v / (|r|^2 + eps)
        vort_sum += w * (glm::cross(diff, v) / (d2 + 1e-4f));
        ++reading.sample_count;
    }

    if (reading.sample_count == 0) {
        // Fall back to nearest particle
        const auto& p = list[nearest_idx];
        const Vec3 v{p.velocity};
        const f32 inv_m = p.position.w;
        const f32 m = (inv_m > kEps) ? (1.0f / inv_m) : 0.0f;
        reading.velocity = v;
        reading.speed = glm::length(v);
        reading.pressure = p.state.y;
        reading.density = p.state.x;
        reading.kinetic_energy = 0.5f * m * glm::dot(v, v);
        reading.vorticity = 0.0f;
        reading.sample_count = 1;
        return reading;
    }

    const f32 inv_w = 1.0f / w_sum;
    reading.velocity = vel_sum * inv_w;
    reading.speed = glm::length(reading.velocity);
    reading.pressure = pres_sum * inv_w;
    reading.density = dens_sum * inv_w;
    reading.kinetic_energy = ke_sum * inv_w;
    reading.vorticity = glm::length(vort_sum * inv_w);
    return reading;
}

std::vector<ProbeReading> sample_line_probe(const ParticleSystem& particles,
                                            const LineProbe& probe) {
    const u32 count = std::max(1u, probe.num_samples);
    std::vector<ProbeReading> results;
    results.reserve(count);

    for (u32 i = 0; i < count; ++i) {
        const f32 t = (count > 1) ? (static_cast<f32>(i) / static_cast<f32>(count - 1)) : 0.0f;
        PointProbe pt{};
        pt.name = probe.name;
        pt.position = probe.start + (probe.end - probe.start) * t;
        pt.radius = probe.radius;
        results.push_back(sample_point_probe(particles, pt));
    }
    return results;
}

TimeSeriesSample record_time_series_sample(const ParticleSystem& particles,
                                           f32 time,
                                           f32 initial_mass,
                                           f32 rest_density) noexcept {
    TimeSeriesSample s{};
    s.time = time;

    const auto& list = particles.particles();
    if (list.empty()) {
        return s;
    }

    f32 speed_sum = 0.0f;
    f32 max_speed = 0.0f;
    f32 pres_sum = 0.0f;
    f32 dens_sum = 0.0f;
    f32 ke_total = 0.0f;
    f32 mass_total = 0.0f;
    Vec3 momentum{0.0f};
    f32 residual_sum = 0.0f;

    const f32 safe_rho0 = std::max(rest_density, 1.0f);

    for (const auto& p : list) {
        const Vec3 v{p.velocity};
        const f32 speed = glm::length(v);
        const f32 inv_m = p.position.w;
        const f32 m = (inv_m > kEps) ? (1.0f / inv_m) : 0.0f;
        const f32 rho = p.state.x;

        speed_sum += speed;
        if (speed > max_speed) max_speed = speed;
        pres_sum += p.state.y;
        dens_sum += rho;
        ke_total += 0.5f * m * glm::dot(v, v);
        mass_total += m;
        momentum += m * v;

        const f32 rel_err = (rho - safe_rho0) / safe_rho0;
        residual_sum += rel_err * rel_err;
    }

    const f32 inv_n = 1.0f / static_cast<f32>(list.size());
    s.mean_velocity = speed_sum * inv_n;
    s.max_velocity = max_speed;
    s.mean_pressure = pres_sum * inv_n;
    s.mean_density = dens_sum * inv_n;
    s.total_kinetic_energy = ke_total;
    s.total_mass = mass_total;
    s.momentum = momentum;
    s.pressure_residual = std::sqrt(residual_sum * inv_n);

    if (initial_mass > kEps) {
        s.mass_error_pct = 100.0f * (mass_total - initial_mass) / initial_mass;
    }
    return s;
}

bool export_csv(const std::string& path, const std::vector<TimeSeriesSample>& samples) {
    std::ofstream out(path);
    if (!out.is_open()) {
        AQUA_LOG_ERROR("ProbeExporter", "Failed to open CSV for writing: ", path);
        return false;
    }

    out << std::fixed << std::setprecision(6);
    out << "time_s,mean_velocity_mps,max_velocity_mps,mean_pressure_pa,mean_density_kgm3,"
           "total_kinetic_energy_j,total_mass_kg,mass_error_pct,"
           "momentum_x_kgmps,momentum_y_kgmps,momentum_z_kgmps,pressure_residual\n";

    for (const auto& s : samples) {
        out << s.time << ','
            << s.mean_velocity << ','
            << s.max_velocity << ','
            << s.mean_pressure << ','
            << s.mean_density << ','
            << s.total_kinetic_energy << ','
            << s.total_mass << ','
            << s.mass_error_pct << ','
            << s.momentum.x << ','
            << s.momentum.y << ','
            << s.momentum.z << ','
            << s.pressure_residual << '\n';
    }
    return out.good();
}

bool export_probe_profile_csv(const std::string& path, const std::vector<ProbeReading>& readings) {
    std::ofstream out(path);
    if (!out.is_open()) {
        AQUA_LOG_ERROR("ProbeExporter", "Failed to open probe CSV for writing: ", path);
        return false;
    }

    out << std::fixed << std::setprecision(6);
    out << "x_m,y_m,z_m,vx_mps,vy_mps,vz_mps,speed_mps,pressure_pa,density_kgm3,"
           "vorticity_s1,kinetic_energy_j,sample_count\n";

    for (const auto& r : readings) {
        out << r.position.x << ','
            << r.position.y << ','
            << r.position.z << ','
            << r.velocity.x << ','
            << r.velocity.y << ','
            << r.velocity.z << ','
            << r.speed << ','
            << r.pressure << ','
            << r.density << ','
            << r.vorticity << ','
            << r.kinetic_energy << ','
            << r.sample_count << '\n';
    }
    return out.good();
}

f32 analytical_hydrostatic_pressure(f32 y, f32 surface_y, f32 rho, f32 g) noexcept {
    const f32 depth = std::max(0.0f, surface_y - y);
    return rho * g * depth;
}

f32 analytical_poiseuille_velocity(f32 y, f32 height, f32 dp_dx, f32 mu) noexcept {
    if (height <= kEps || std::abs(mu) <= kEps) {
        return 0.0f;
    }
    if (y <= 0.0f || y >= height) {
        return 0.0f;
    }
    // u(y) = -(dp/dx) / (2 * mu) * y * (H - y)
    return (-dp_dx / (2.0f * mu)) * y * (height - y);
}

f32 analytical_couette_velocity(f32 y, f32 height, f32 u_top) noexcept {
    if (height <= kEps) {
        return 0.0f;
    }
    const f32 t = std::clamp(y / height, 0.0f, 1.0f);
    return u_top * t;
}

f32 compute_l2_error(const std::vector<f32>& numerical,
                     const std::vector<f32>& analytical) noexcept {
    const usize n = std::min(numerical.size(), analytical.size());
    if (n == 0) {
        return 0.0f;
    }

    f64 sum_sq = 0.0;
    for (usize i = 0; i < n; ++i) {
        const f64 diff = static_cast<f64>(numerical[i]) - static_cast<f64>(analytical[i]);
        sum_sq += diff * diff;
    }
    return static_cast<f32>(std::sqrt(sum_sq / static_cast<f64>(n)));
}

} // namespace aqua
