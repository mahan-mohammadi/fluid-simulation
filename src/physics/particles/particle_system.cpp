#include "physics/particles/particle_system.hpp"
#include "core/logger.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace aqua {

QualitySettings get_quality_settings(QualityPreset preset) noexcept {
    switch (preset) {
        case QualityPreset::Low:
            return QualitySettings{
                .preset = QualityPreset::Low,
                .max_particles = 16384,
                .smoothing_radius = 0.065f,
                .particle_spacing = 0.034f,
                .substeps = 1,
                .dfsph_iterations = 1,
                .enable_foam = false,
                .enable_vorticity = false,
            };
        case QualityPreset::Medium:
            return QualitySettings{
                .preset = QualityPreset::Medium,
                .max_particles = 32768,
                .smoothing_radius = 0.055f,
                .particle_spacing = 0.028f,
                .substeps = 2,
                .dfsph_iterations = 2,
                .enable_foam = true,
                .enable_vorticity = true,
            };
        case QualityPreset::High:
            return QualitySettings{
                .preset = QualityPreset::High,
                .max_particles = 65536,
                .smoothing_radius = 0.045f,
                .particle_spacing = 0.023f,
                .substeps = 2,
                .dfsph_iterations = 3,
                .enable_foam = true,
                .enable_vorticity = true,
            };
        case QualityPreset::Ultra:
            return QualitySettings{
                .preset = QualityPreset::Ultra,
                .max_particles = 131072,
                .smoothing_radius = 0.038f,
                .particle_spacing = 0.019f,
                .substeps = 3,
                .dfsph_iterations = 4,
                .enable_foam = true,
                .enable_vorticity = true,
            };
        case QualityPreset::Experimental:
            return QualitySettings{
                .preset = QualityPreset::Experimental,
                .max_particles = 262144,
                .smoothing_radius = 0.032f,
                .particle_spacing = 0.016f,
                .substeps = 4,
                .dfsph_iterations = 5,
                .enable_foam = true,
                .enable_vorticity = true,
            };
    }
    return get_quality_settings(QualityPreset::Medium);
}

std::string_view quality_preset_name(QualityPreset preset) noexcept {
    switch (preset) {
        case QualityPreset::Low:          return "Low";
        case QualityPreset::Medium:       return "Medium";
        case QualityPreset::High:         return "High";
        case QualityPreset::Ultra:        return "Ultra";
        case QualityPreset::Experimental: return "Experimental";
    }
    return "Unknown";
}

ParticleSystem::ParticleSystem(u32 max_particles)
    : max_particles_(max_particles) {
    particles_.reserve(max_particles_);
}

void ParticleSystem::reserve(u32 max_particles) {
    max_particles_ = max_particles;
    particles_.reserve(max_particles_);
}

void ParticleSystem::clear() {
    particles_.clear();
}

void ParticleSystem::apply_quality_preset(QualityPreset preset, SimConfig& config) {
    const QualitySettings settings = get_quality_settings(preset);
    current_preset_ = preset;
    max_particles_ = settings.max_particles;
    config.max_particles = settings.max_particles;
    config.smoothing_radius = settings.smoothing_radius;
    config.substeps = settings.substeps;
    particles_.reserve(max_particles_);
    if (particles_.size() > max_particles_) {
        particles_.resize(max_particles_);
    }
    AQUA_LOG_INFO("Physics", "Applied quality preset ", quality_preset_name(preset),
                  " (max_particles=", max_particles_, ", h=", settings.smoothing_radius, ")");
}

u32 ParticleSystem::spawn_particle(const Vec3& position,
                                   const Vec3& velocity,
                                   f32 mass,
                                   u32 flags) {
    if (particles_.size() >= max_particles_) {
        return UINT32_MAX;
    }

    const f32 inv_mass = (mass > 0.0f) ? (1.0f / mass) : 0.0f;
    const f32 speed = glm::length(velocity);

    SimParticle p{};
    p.position = Vec4{position, inv_mass};
    p.velocity = Vec4{velocity, speed};
    p.force    = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    p.state    = Vec4{0.0f, 0.0f, 0.0f, pack_flags(flags)};

    const u32 index = static_cast<u32>(particles_.size());
    particles_.push_back(p);
    return index;
}

u32 ParticleSystem::spawn_block(const Vec3& min_corner,
                                const Vec3& max_corner,
                                f32 spacing,
                                const Vec3& initial_velocity,
                                f32 mass) {
    if (spacing <= 1e-5f) {
        return 0;
    }

    u32 spawned = 0;
    const u32 flags = static_cast<u32>(ParticleFlags::Active | ParticleFlags::Fluid);

    for (f32 z = min_corner.z; z <= max_corner.z; z += spacing) {
        for (f32 y = min_corner.y; y <= max_corner.y; y += spacing) {
            for (f32 x = min_corner.x; x <= max_corner.x; x += spacing) {
                if (particles_.size() >= max_particles_) {
                    return spawned;
                }
                // Small deterministic jitter to avoid perfect grid symmetry artifacts
                const f32 jx = (next_rand_float() - 0.5f) * spacing * 0.08f;
                const f32 jy = (next_rand_float() - 0.5f) * spacing * 0.08f;
                const f32 jz = (next_rand_float() - 0.5f) * spacing * 0.08f;
                spawn_particle(Vec3{x + jx, y + jy, z + jz}, initial_velocity, mass, flags);
                ++spawned;
            }
        }
    }
    return spawned;
}

u32 ParticleSystem::add_emitter(const EmitterDef& emitter) {
    EmitterDef copy = emitter;
    copy.id = next_emitter_id_++;
    copy.direction = (glm::length(copy.direction) > 1e-6f)
        ? glm::normalize(copy.direction)
        : Vec3{0.0f, -1.0f, 0.0f};
    emitters_.push_back(copy);
    return copy.id;
}

bool ParticleSystem::remove_emitter(u32 id) {
    auto it = std::find_if(emitters_.begin(), emitters_.end(),
                           [id](const EmitterDef& e) { return e.id == id; });
    if (it == emitters_.end()) {
        return false;
    }
    emitters_.erase(it);
    return true;
}

void ParticleSystem::clear_emitters() {
    emitters_.clear();
}

u32 ParticleSystem::step_emitters(f32 dt, f32 default_mass) {
    if (dt <= 0.0f || particles_.size() >= max_particles_) {
        return 0;
    }

    constexpr f32 kTwoPi = 6.28318530717958647692f;
    u32 total_spawned = 0;
    const u32 flags = static_cast<u32>(ParticleFlags::Active | ParticleFlags::Fluid);

    for (auto& emitter : emitters_) {
        if (!emitter.active || emitter.emit_rate <= 0.0f) {
            continue;
        }
        emitter.accumulator += emitter.emit_rate * dt;
        const u32 to_emit = static_cast<u32>(emitter.accumulator);
        emitter.accumulator -= static_cast<f32>(to_emit);

        // Build orthonormal basis around emitter direction
        const Vec3 dir = emitter.direction;
        const Vec3 ref = (std::abs(dir.y) < 0.9f) ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f};
        const Vec3 right = glm::normalize(glm::cross(dir, ref));
        const Vec3 up = glm::cross(right, dir);

        for (u32 i = 0; i < to_emit; ++i) {
            if (particles_.size() >= max_particles_) {
                return total_spawned;
            }
            Vec3 pos = emitter.position;
            switch (emitter.shape) {
                case EmitterShape::Point:
                    break;
                case EmitterShape::Sphere: {
                    const f32 r = emitter.extents.x * std::cbrt(next_rand_float());
                    const f32 theta = kTwoPi * next_rand_float();
                    const f32 z = 2.0f * next_rand_float() - 1.0f;
                    const f32 s = std::sqrt(std::max(0.0f, 1.0f - z * z));
                    pos += Vec3{s * std::cos(theta), s * std::sin(theta), z} * r;
                    break;
                }
                case EmitterShape::Box: {
                    const f32 ox = (2.0f * next_rand_float() - 1.0f) * emitter.extents.x;
                    const f32 oy = (2.0f * next_rand_float() - 1.0f) * emitter.extents.y;
                    const f32 oz = (2.0f * next_rand_float() - 1.0f) * emitter.extents.z;
                    pos += Vec3{ox, oy, oz};
                    break;
                }
                case EmitterShape::Disk: {
                    const f32 r = emitter.extents.x * std::sqrt(next_rand_float());
                    const f32 theta = kTwoPi * next_rand_float();
                    pos += right * (r * std::cos(theta)) + up * (r * std::sin(theta));
                    break;
                }
            }

            const Vec3 vel = dir * emitter.speed;
            spawn_particle(pos, vel, default_mass, flags);
            ++total_spawned;
        }
    }
    return total_spawned;
}

ParticleStats ParticleSystem::compute_stats() const noexcept {
    ParticleStats stats{};
    stats.total_count = static_cast<u32>(particles_.size());
    stats.max_capacity = max_particles_;

    for (const auto& p : particles_) {
        const u32 flags = unpack_flags(p.state.w);
        if (has_flag(flags, ParticleFlags::Active)) ++stats.active_count;
        if (has_flag(flags, ParticleFlags::Fluid))  ++stats.fluid_count;
        if (has_flag(flags, ParticleFlags::Foam))   ++stats.foam_count;
        if (has_flag(flags, ParticleFlags::Spray))  ++stats.spray_count;
    }
    return stats;
}

f32 ParticleSystem::pack_flags(u32 flags) noexcept {
    f32 packed = 0.0f;
    std::memcpy(&packed, &flags, sizeof(f32));
    return packed;
}

u32 ParticleSystem::unpack_flags(f32 packed) noexcept {
    u32 flags = 0u;
    std::memcpy(&flags, &packed, sizeof(u32));
    return flags;
}

f32 ParticleSystem::next_rand_float() noexcept {
    // xorshift32
    u32 x = rng_state_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state_ = x;
    return static_cast<f32>(x & 0x00FFFFFFu) / static_cast<f32>(0x01000000u);
}

} // namespace aqua
