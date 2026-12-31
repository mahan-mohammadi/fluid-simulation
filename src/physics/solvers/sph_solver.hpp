#pragma once

#include "core/types.hpp"
#include "core/config.hpp"
#include "physics/particles/particle_system.hpp"
#include "physics/collisions/collision_system.hpp"
#include "vulkan/vk_buffer.hpp"
#include "vulkan/vk_pipeline.hpp"
#include "vulkan/vk_shader.hpp"
#include <vulkan/vulkan.h>
#include <string>
#include <vector>

namespace aqua {

class VkContext;

enum class SolverMode : u32 {
    WCSPH = 0, // Weakly Compressible SPH (Tait EOS)
    DFSPH = 1, // Divergence-Free SPH (pressure + divergence projection)
};

// GPU uniform buffer matching shaders/compute/*.comp
struct alignas(16) SphParams {
    Vec4 gravity{0.0f, -9.81f, 0.0f, 0.0f};       // xyz = gravity, w = dt
    Vec4 bounds_min{-1.0f, 0.0f, -1.0f, 0.0f};    // xyz = min, w = smoothing_radius
    Vec4 bounds_max{1.0f, 2.0f, 1.0f, 0.0f};      // xyz = max, w = cell_size
    Vec4 fluid_params{1000.0f, 50.0f, 0.02f, 0.05f}; // x = rest_density, y = stiffness, z = viscosity, w = surface_tension
    Vec4 solver_params{1.0f, 0.002f, 0.3f, 0.15f};   // x = particle_mass, y = max_dt, z = restitution, w = friction
    IVec3 grid_dim{32, 32, 32};
    u32 particle_count{0};
    u32 solver_mode{static_cast<u32>(SolverMode::WCSPH)};
    u32 grid_table_size{32768};
    f32 vorticity_strength{0.02f};
    f32 foam_threshold{2.5f};
};

struct SolverStats {
    f32 last_dt{0.0f};
    f32 avg_density{0.0f};
    f32 max_speed{0.0f};
    u32 substeps_executed{0};
    u32 active_particles{0};
};

class SphSolver {
public:
    SphSolver() = default;
    ~SphSolver();

    SphSolver(const SphSolver&) = delete;
    SphSolver& operator=(const SphSolver&) = delete;

    void configure(const SimConfig& config, SolverMode mode = SolverMode::WCSPH);

    // Adaptive CFL timestep calculation
    [[nodiscard]] f32 compute_cfl_dt(const ParticleSystem& particles,
                                     f32 max_dt,
                                     f32 cfl_factor = 0.4f) const noexcept;

    // CPU reference stepper (useful for validation tests and headless simulation)
    void step_cpu(ParticleSystem& particles,
                  CollisionSystem& collisions,
                  f32 frame_dt);

    // GPU compute orchestration
    bool init_gpu(const VkContext& ctx,
                  u32 max_particles,
                  const std::string& shader_dir = "shaders/compute");
    void shutdown_gpu();
    void upload_particles(const ParticleSystem& particles);
    void update_params_gpu(u32 particle_count, f32 dt);
    void record_compute_pass(VkCommandBuffer cmd, u32 particle_count);

    [[nodiscard]] bool gpu_ready() const noexcept { return gpu_initialized_; }
    [[nodiscard]] VkBuffer particle_buffer() const noexcept { return particle_buffer_.handle(); }
    [[nodiscard]] const SphParams& params() const noexcept { return params_; }
    [[nodiscard]] const SolverStats& stats() const noexcept { return stats_; }
    [[nodiscard]] SolverMode mode() const noexcept { return mode_; }
    void set_mode(SolverMode mode) noexcept {
        mode_ = mode;
        params_.solver_mode = static_cast<u32>(mode);
    }

private:
    // CPU SPH kernel helpers
    [[nodiscard]] f32 poly6_kernel(f32 r2, f32 h, f32 h2) const noexcept;
    [[nodiscard]] Vec3 spiky_grad(const Vec3& r_vec, f32 r, f32 h) const noexcept;
    [[nodiscard]] f32 viscosity_laplacian(f32 r, f32 h) const noexcept;

    void cpu_density_pressure(std::vector<SimParticle>& p);
    void cpu_forces(std::vector<SimParticle>& p, const CollisionSystem& collisions);
    void cpu_integrate(std::vector<SimParticle>& p, CollisionSystem& collisions, f32 dt);

    SolverMode mode_{SolverMode::WCSPH};
    SphParams params_{};
    SolverStats stats_{};
    u32 substeps_{2};
    u32 dfsph_iterations_{2};
    f32 particle_mass_{0.02f};

    // Vulkan GPU compute resources
    VkDevice device_{VK_NULL_HANDLE};
    bool gpu_initialized_{false};
    u32 gpu_max_particles_{0};

    VkBufferWrapper particle_buffer_{};
    VkBufferWrapper params_buffer_{};
    VkBufferWrapper cell_counts_buffer_{};
    VkBufferWrapper cell_indices_buffer_{};

    VkDescriptorSetLayout desc_set_layout_{VK_NULL_HANDLE};
    VkDescriptorPool desc_pool_{VK_NULL_HANDLE};
    VkDescriptorSet desc_set_{VK_NULL_HANDLE};

    VkShader hash_shader_{};
    VkShader density_shader_{};
    VkShader forces_shader_{};
    VkShader integrate_shader_{};

    VkPipelineWrapper hash_pipeline_{};
    VkPipelineWrapper density_pipeline_{};
    VkPipelineWrapper forces_pipeline_{};
    VkPipelineWrapper integrate_pipeline_{};
};

} // namespace aqua
