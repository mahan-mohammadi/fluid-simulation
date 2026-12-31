#pragma once

#include "core/types.hpp"
#include "physics/particles/particle_system.hpp"
#include <string>
#include <vector>

namespace aqua {

struct ProbeReading {
    Vec3 position{0.0f};
    Vec3 velocity{0.0f};
    f32 speed{0.0f};
    f32 pressure{0.0f};
    f32 density{0.0f};
    f32 vorticity{0.0f};
    f32 kinetic_energy{0.0f};
    u32 sample_count{0};
};

struct PointProbe {
    std::string name{"probe"};
    Vec3 position{0.0f};
    f32 radius{0.08f};
};

struct LineProbe {
    std::string name{"line_probe"};
    Vec3 start{0.0f};
    Vec3 end{0.0f, 1.0f, 0.0f};
    u32 num_samples{16};
    f32 radius{0.08f};
};

struct TimeSeriesSample {
    f32 time{0.0f};
    f32 mean_velocity{0.0f};
    f32 max_velocity{0.0f};
    f32 mean_pressure{0.0f};
    f32 mean_density{0.0f};
    f32 total_kinetic_energy{0.0f};
    f32 total_mass{0.0f};
    f32 mass_error_pct{0.0f};
    Vec3 momentum{0.0f};
    f32 pressure_residual{0.0f};
};

// Sample fluid fields at a single point using inverse-distance weighting
[[nodiscard]] ProbeReading sample_point_probe(const ParticleSystem& particles,
                                              const PointProbe& probe) noexcept;

// Sample fluid fields along a line segment
[[nodiscard]] std::vector<ProbeReading> sample_line_probe(const ParticleSystem& particles,
                                                          const LineProbe& probe);

// Record global conservation and residual diagnostics
[[nodiscard]] TimeSeriesSample record_time_series_sample(const ParticleSystem& particles,
                                                         f32 time,
                                                         f32 initial_mass,
                                                         f32 rest_density) noexcept;

// CSV exporters (SI units)
bool export_csv(const std::string& path, const std::vector<TimeSeriesSample>& samples);
bool export_probe_profile_csv(const std::string& path, const std::vector<ProbeReading>& readings);

// Analytical reference solutions for validation
[[nodiscard]] f32 analytical_hydrostatic_pressure(f32 y,
                                                  f32 surface_y,
                                                  f32 rho = 1000.0f,
                                                  f32 g = 9.81f) noexcept;

[[nodiscard]] f32 analytical_poiseuille_velocity(f32 y,
                                                 f32 height,
                                                 f32 dp_dx,
                                                 f32 mu) noexcept;

[[nodiscard]] f32 analytical_couette_velocity(f32 y,
                                              f32 height,
                                              f32 u_top) noexcept;

// Relative/absolute L2 norm error between numerical and analytical profiles
[[nodiscard]] f32 compute_l2_error(const std::vector<f32>& numerical,
                                   const std::vector<f32>& analytical) noexcept;

} // namespace aqua
