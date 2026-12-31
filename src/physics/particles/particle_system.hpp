#pragma once

#include "core/types.hpp"
#include "core/config.hpp"
#include <vector>
#include <string_view>

namespace aqua {

enum class ParticleFlags : u32 {
    None     = 0,
    Active   = 1u << 0,
    Fluid    = 1u << 1,
    Foam     = 1u << 2,
    Spray    = 1u << 3,
    Bubble   = 1u << 4,
    Boundary = 1u << 5,
};

inline ParticleFlags operator|(ParticleFlags a, ParticleFlags b) noexcept {
    return static_cast<ParticleFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}

inline ParticleFlags operator&(ParticleFlags a, ParticleFlags b) noexcept {
    return static_cast<ParticleFlags>(static_cast<u32>(a) & static_cast<u32>(b));
}

inline bool has_flag(u32 flags, ParticleFlags flag) noexcept {
    return (flags & static_cast<u32>(flag)) != 0u;
}

// GPU/CPU shared particle layout (std430 aligned, 64 bytes per particle)
struct alignas(16) SimParticle {
    Vec4 position{0.0f, 0.0f, 0.0f, 1.0f}; // xyz = position, w = inverse mass
    Vec4 velocity{0.0f, 0.0f, 0.0f, 0.0f}; // xyz = velocity, w = speed
    Vec4 force{0.0f, 0.0f, 0.0f, 0.0f};    // xyz = accumulated force, w = age
    Vec4 state{0.0f, 0.0f, 0.0f, 0.0f};    // x = density, y = pressure, z = foam, w = float-packed flags
};

static_assert(sizeof(SimParticle) == 64, "SimParticle must be 64 bytes for std430 alignment");

enum class QualityPreset : u32 {
    Low = 0,
    Medium,
    High,
    Ultra,
    Experimental,
};

struct QualitySettings {
    QualityPreset preset{QualityPreset::Medium};
    u32 max_particles{32768};
    f32 smoothing_radius{0.055f};
    f32 particle_spacing{0.028f};
    u32 substeps{2};
    u32 dfsph_iterations{2};
    bool enable_foam{true};
    bool enable_vorticity{true};
};

[[nodiscard]] QualitySettings get_quality_settings(QualityPreset preset) noexcept;
[[nodiscard]] std::string_view quality_preset_name(QualityPreset preset) noexcept;

enum class EmitterShape : u32 {
    Point = 0,
    Sphere,
    Box,
    Disk,
};

struct EmitterDef {
    u32 id{0};
    EmitterShape shape{EmitterShape::Sphere};
    Vec3 position{0.0f, 1.0f, 0.0f};
    Vec3 direction{0.0f, -1.0f, 0.0f};
    Vec3 extents{0.1f, 0.1f, 0.1f}; // x = radius for Sphere/Disk, half-extents for Box
    f32 speed{1.0f};
    f32 emit_rate{500.0f}; // particles per second
    f32 accumulator{0.0f};
    bool active{true};
};

struct ParticleStats {
    u32 total_count{0};
    u32 active_count{0};
    u32 fluid_count{0};
    u32 foam_count{0};
    u32 spray_count{0};
    u32 max_capacity{0};
};

class ParticleSystem {
public:
    ParticleSystem() = default;
    explicit ParticleSystem(u32 max_particles);

    void reserve(u32 max_particles);
    void clear();
    void apply_quality_preset(QualityPreset preset, SimConfig& config);

    u32 spawn_particle(const Vec3& position,
                       const Vec3& velocity = Vec3{0.0f},
                       f32 mass = 1.0f,
                       u32 flags = static_cast<u32>(ParticleFlags::Active | ParticleFlags::Fluid));

    u32 spawn_block(const Vec3& min_corner,
                    const Vec3& max_corner,
                    f32 spacing,
                    const Vec3& initial_velocity = Vec3{0.0f},
                    f32 mass = 1.0f);

    u32 add_emitter(const EmitterDef& emitter);
    bool remove_emitter(u32 id);
    void clear_emitters();
    u32 step_emitters(f32 dt, f32 default_mass = 1.0f);

    [[nodiscard]] std::vector<SimParticle>& particles() noexcept { return particles_; }
    [[nodiscard]] const std::vector<SimParticle>& particles() const noexcept { return particles_; }
    [[nodiscard]] const std::vector<EmitterDef>& emitters() const noexcept { return emitters_; }
    [[nodiscard]] u32 max_particles() const noexcept { return max_particles_; }
    [[nodiscard]] u32 count() const noexcept { return static_cast<u32>(particles_.size()); }
    [[nodiscard]] QualityPreset current_preset() const noexcept { return current_preset_; }
    [[nodiscard]] ParticleStats compute_stats() const noexcept;

    [[nodiscard]] static f32 pack_flags(u32 flags) noexcept;
    [[nodiscard]] static u32 unpack_flags(f32 packed) noexcept;

private:
    std::vector<SimParticle> particles_{};
    std::vector<EmitterDef> emitters_{};
    u32 max_particles_{65536};
    u32 next_emitter_id_{1};
    u32 rng_state_{0x12345678u};
    QualityPreset current_preset_{QualityPreset::Medium};

    [[nodiscard]] f32 next_rand_float() noexcept;
};

} // namespace aqua
