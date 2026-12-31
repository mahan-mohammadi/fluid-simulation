#include "physics/solvers/sph_solver.hpp"
#include "core/logger.hpp"
#include "core/profiler.hpp"
#include "vulkan/vk_context.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace aqua {

namespace {
constexpr f32 kPi = 3.14159265358979323846f;
constexpr f32 kEps = 1e-6f;
constexpr u32 kWorkgroupSize = 256u;

u32 div_ceil(u32 a, u32 b) noexcept {
    return (a + b - 1u) / b;
}
} // namespace

SphSolver::~SphSolver() {
    shutdown_gpu();
}

void SphSolver::configure(const SimConfig& config, SolverMode mode) {
    mode_ = mode;
    substeps_ = std::max(1u, config.substeps);

    const f32 h = std::max(config.smoothing_radius, 1e-3f);
    const f32 rest_density = std::max(config.rest_density, 1.0f);
    // Estimate particle mass from rest density and spacing (~0.5 * h)^3
    const f32 spacing = h * 0.55f;
    particle_mass_ = rest_density * spacing * spacing * spacing;

    const Vec3 extent = config.bounds.extent();
    const IVec3 grid_dim{
        std::max(1, static_cast<i32>(std::ceil(extent.x / h))),
        std::max(1, static_cast<i32>(std::ceil(extent.y / h))),
        std::max(1, static_cast<i32>(std::ceil(extent.z / h))),
    };

    params_.gravity = Vec4{config.gravity, config.fixed_dt};
    params_.bounds_min = Vec4{config.bounds.min, h};
    params_.bounds_max = Vec4{config.bounds.max, h};
    params_.fluid_params = Vec4{rest_density, config.stiffness, config.viscosity, config.surface_tension};
    params_.solver_params = Vec4{particle_mass_, config.fixed_dt, 0.3f, 0.15f};
    params_.grid_dim = grid_dim;
    params_.solver_mode = static_cast<u32>(mode);
    params_.grid_table_size = static_cast<u32>(std::max(1, grid_dim.x * grid_dim.y * grid_dim.z));
}

f32 SphSolver::poly6_kernel(f32 r2, f32 h, f32 h2) const noexcept {
    if (r2 >= h2) return 0.0f;
    const f32 diff = h2 - r2;
    const f32 h9 = std::pow(h, 9.0f);
    const f32 coeff = 315.0f / (64.0f * kPi * h9);
    return coeff * diff * diff * diff;
}

Vec3 SphSolver::spiky_grad(const Vec3& r_vec, f32 r, f32 h) const noexcept {
    if (r <= kEps || r >= h) return Vec3{0.0f};
    const f32 diff = h - r;
    const f32 h6 = std::pow(h, 6.0f);
    const f32 coeff = -45.0f / (kPi * h6);
    return (coeff * diff * diff / r) * r_vec;
}

f32 SphSolver::viscosity_laplacian(f32 r, f32 h) const noexcept {
    if (r >= h) return 0.0f;
    const f32 h6 = std::pow(h, 6.0f);
    const f32 coeff = 45.0f / (kPi * h6);
    return coeff * (h - r);
}

f32 SphSolver::compute_cfl_dt(const ParticleSystem& particles,
                              f32 max_dt,
                              f32 cfl_factor) const noexcept {
    f32 max_speed = 0.0f;
    for (const auto& p : particles.particles()) {
        const f32 s = glm::length(Vec3{p.velocity});
        if (s > max_speed) max_speed = s;
    }
    const f32 h = params_.bounds_min.w;
    if (max_speed < kEps) {
        return max_dt;
    }
    const f32 cfl_dt = cfl_factor * (h / max_speed);
    return std::clamp(cfl_dt, 1.0f / 600.0f, max_dt);
}

void SphSolver::cpu_density_pressure(std::vector<SimParticle>& particles) {
    const f32 h = params_.bounds_min.w;
    const f32 h2 = h * h;
    const f32 rest_density = params_.fluid_params.x;
    const f32 stiffness = params_.fluid_params.y;
    const f32 mass = params_.solver_params.x;
    const usize n = particles.size();

    f32 density_sum = 0.0f;
    for (usize i = 0; i < n; ++i) {
        const Vec3 pi{particles[i].position};
        f32 rho = 0.0f;
        for (usize j = 0; j < n; ++j) {
            const Vec3 diff = pi - Vec3{particles[j].position};
            const f32 r2 = glm::dot(diff, diff);
            if (r2 < h2) {
                rho += mass * poly6_kernel(r2, h, h2);
            }
        }
        rho = std::max(rho, rest_density * 0.1f);
        particles[i].state.x = rho;

        if (mode_ == SolverMode::WCSPH) {
            // Tait equation of state (gamma = 7)
            const f32 ratio = rho / rest_density;
            const f32 eos = stiffness * (std::pow(ratio, 7.0f) - 1.0f);
            particles[i].state.y = std::max(0.0f, eos);
        } else {
            // DFSPH-style linear stiffness pressure estimate
            const f32 err = std::max(0.0f, rho - rest_density);
            particles[i].state.y = stiffness * err;
        }
        density_sum += rho;
    }
    stats_.avg_density = (n > 0) ? (density_sum / static_cast<f32>(n)) : 0.0f;
}

void SphSolver::cpu_forces(std::vector<SimParticle>& particles,
                           const CollisionSystem& /*collisions*/) {
    const f32 h = params_.bounds_min.w;
    const f32 h2 = h * h;
    const f32 rest_density = params_.fluid_params.x;
    const f32 visc = params_.fluid_params.z;
    const f32 surface_tension = params_.fluid_params.w;
    const f32 mass = params_.solver_params.x;
    const Vec3 gravity{params_.gravity};
    const usize n = particles.size();

    for (usize i = 0; i < n; ++i) {
        const Vec3 pi{particles[i].position};
        const Vec3 vi{particles[i].velocity};
        const f32 rho_i = std::max(particles[i].state.x, rest_density * 0.1f);
        const f32 p_i = particles[i].state.y;

        Vec3 f_pressure{0.0f};
        Vec3 f_viscosity{0.0f};
        Vec3 color_grad{0.0f};
        f32 neighbor_speed_diff = 0.0f;

        for (usize j = 0; j < n; ++j) {
            if (i == j) continue;
            const Vec3 r_vec = pi - Vec3{particles[j].position};
            const f32 r2 = glm::dot(r_vec, r_vec);
            if (r2 >= h2 || r2 <= kEps) continue;

            const f32 r = std::sqrt(r2);
            const f32 rho_j = std::max(particles[j].state.x, rest_density * 0.1f);
            const f32 p_j = particles[j].state.y;
            const Vec3 vj{particles[j].velocity};

            // Symmetric pressure gradient
            const Vec3 grad = spiky_grad(r_vec, r, h);
            const f32 pressure_term = (p_i / (rho_i * rho_i)) + (p_j / (rho_j * rho_j));
            f_pressure -= mass * rho_i * pressure_term * grad;

            // Viscosity Laplacian
            const f32 lap = viscosity_laplacian(r, h);
            f_viscosity += visc * mass * ((vj - vi) / rho_j) * lap;

            // Surface tension normal estimation
            color_grad += (mass / rho_j) * grad;

            // Foam kinetic difference indicator
            neighbor_speed_diff += glm::length(vi - vj) * (1.0f - r / h);
        }

        const f32 color_len = glm::length(color_grad);
        Vec3 f_surface{0.0f};
        if (color_len > 1e-3f) {
            f_surface = -surface_tension * (color_grad / color_len) * color_len;
        }

        const Vec3 f_gravity = gravity * mass;
        const Vec3 total_force = f_pressure + f_viscosity + f_surface + f_gravity;
        particles[i].force = Vec4{total_force, particles[i].force.w};

        // Accumulate foam energy when relative neighbor speeds exceed threshold
        const f32 foam_delta = (neighbor_speed_diff > params_.foam_threshold) ? 0.05f : -0.02f;
        particles[i].state.z = std::clamp(particles[i].state.z + foam_delta, 0.0f, 1.0f);
    }
}

void SphSolver::cpu_integrate(std::vector<SimParticle>& particles,
                              CollisionSystem& collisions,
                              f32 dt) {
    const f32 rest_density = params_.fluid_params.x;
    f32 max_speed = 0.0f;

    for (auto& p : particles) {
        const f32 inv_mass = p.position.w;
        const Vec3 acc = Vec3{p.force} * inv_mass;
        Vec3 vel = Vec3{p.velocity} + acc * dt;
        // Clamp extreme velocities for numerical stability
        const f32 speed = glm::length(vel);
        constexpr f32 kMaxSpeed = 25.0f;
        if (speed > kMaxSpeed) {
            vel = (vel / speed) * kMaxSpeed;
        }
        const Vec3 pos = Vec3{p.position} + vel * dt;

        p.position = Vec4{pos, inv_mass};
        p.velocity = Vec4{vel, glm::length(vel)};
        p.force.w += dt; // age

        collisions.resolve_particle(p, dt, rest_density);
        collisions.resolve_domain(p);

        if (p.velocity.w > max_speed) max_speed = p.velocity.w;
    }

    stats_.max_speed = max_speed;
}

void SphSolver::step_cpu(ParticleSystem& particles,
                         CollisionSystem& collisions,
                         f32 frame_dt) {
    AQUA_PROFILE_SCOPE("SphSolver::step_cpu");
    if (frame_dt <= 0.0f || particles.count() == 0) {
        return;
    }

    const f32 target_dt = std::min(frame_dt, params_.solver_params.y * static_cast<f32>(substeps_));
    const f32 max_sub_dt = target_dt / static_cast<f32>(substeps_);
    const f32 dt = compute_cfl_dt(particles, max_sub_dt);

    params_.gravity.w = dt;
    params_.particle_count = particles.count();

    u32 executed = 0;
    f32 remaining = target_dt;
    while (remaining > kEps && executed < substeps_ * 2u) {
        const f32 step_dt = std::min(dt, remaining);
        collisions.begin_step();
        cpu_density_pressure(particles.particles());
        cpu_forces(particles.particles(), collisions);
        cpu_integrate(particles.particles(), collisions, step_dt);
        collisions.step_rigid_bodies(step_dt, Vec3{params_.gravity}, params_.fluid_params.x);
        remaining -= step_dt;
        ++executed;
    }

    stats_.last_dt = dt;
    stats_.substeps_executed = executed;
    stats_.active_particles = particles.count();
}

bool SphSolver::init_gpu(const VkContext& ctx,
                         u32 max_particles,
                         const std::string& shader_dir) {
    shutdown_gpu();
    device_ = ctx.device();
    gpu_max_particles_ = max_particles;

    const VkDeviceSize particle_bytes = static_cast<VkDeviceSize>(max_particles) * sizeof(SimParticle);
    const VkDeviceSize params_bytes = sizeof(SphParams);
    const VkDeviceSize cell_bytes = static_cast<VkDeviceSize>(params_.grid_table_size) * sizeof(u32);
    const VkDeviceSize index_bytes = static_cast<VkDeviceSize>(max_particles) * sizeof(u32);

    if (!particle_buffer_.create(ctx, particle_bytes,
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
            VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
        AQUA_LOG_ERROR("SphSolver", "Failed to create particle SSBO");
        return false;
    }
    if (!params_buffer_.create(ctx, params_bytes,
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
        AQUA_LOG_ERROR("SphSolver", "Failed to create params UBO");
        return false;
    }
    if (!cell_counts_buffer_.create(ctx, cell_bytes,
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
        AQUA_LOG_ERROR("SphSolver", "Failed to create spatial hash cell count SSBO");
        return false;
    }
    if (!cell_indices_buffer_.create(ctx, index_bytes,
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
        AQUA_LOG_ERROR("SphSolver", "Failed to create spatial hash cell index SSBO");
        return false;
    }

    // Bindings: 0 = Particles SSBO, 1 = Params UBO, 2 = CellCounts SSBO, 3 = CellIndices SSBO
    std::array<VkDescriptorSetLayoutBinding, 4> bindings{};
    bindings[0] = {0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    bindings[1] = {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    bindings[2] = {2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    bindings[3] = {3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};

    VkDescriptorSetLayoutCreateInfo layout_info{};
    layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layout_info.bindingCount = static_cast<u32>(bindings.size());
    layout_info.pBindings = bindings.data();
    if (vkCreateDescriptorSetLayout(device_, &layout_info, nullptr, &desc_set_layout_) != VK_SUCCESS) {
        AQUA_LOG_ERROR("SphSolver", "Failed to create compute descriptor set layout");
        return false;
    }

    std::array<VkDescriptorPoolSize, 2> pool_sizes{};
    pool_sizes[0] = {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3};
    pool_sizes[1] = {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1};

    VkDescriptorPoolCreateInfo pool_info{};
    pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool_info.maxSets = 1;
    pool_info.poolSizeCount = static_cast<u32>(pool_sizes.size());
    pool_info.pPoolSizes = pool_sizes.data();
    if (vkCreateDescriptorPool(device_, &pool_info, nullptr, &desc_pool_) != VK_SUCCESS) {
        AQUA_LOG_ERROR("SphSolver", "Failed to create compute descriptor pool");
        return false;
    }

    VkDescriptorSetAllocateInfo alloc_info{};
    alloc_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    alloc_info.descriptorPool = desc_pool_;
    alloc_info.descriptorSetCount = 1;
    alloc_info.pSetLayouts = &desc_set_layout_;
    if (vkAllocateDescriptorSets(device_, &alloc_info, &desc_set_) != VK_SUCCESS) {
        AQUA_LOG_ERROR("SphSolver", "Failed to allocate compute descriptor set");
        return false;
    }

    VkDescriptorBufferInfo p_info{particle_buffer_.handle(), 0, particle_bytes};
    VkDescriptorBufferInfo u_info{params_buffer_.handle(), 0, params_bytes};
    VkDescriptorBufferInfo c_info{cell_counts_buffer_.handle(), 0, cell_bytes};
    VkDescriptorBufferInfo i_info{cell_indices_buffer_.handle(), 0, index_bytes};

    std::array<VkWriteDescriptorSet, 4> writes{};
    writes[0] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, desc_set_, 0, 0, 1,
                 VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &p_info, nullptr};
    writes[1] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, desc_set_, 1, 0, 1,
                 VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &u_info, nullptr};
    writes[2] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, desc_set_, 2, 0, 1,
                 VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &c_info, nullptr};
    writes[3] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, desc_set_, 3, 0, 1,
                 VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &i_info, nullptr};
    vkUpdateDescriptorSets(device_, static_cast<u32>(writes.size()), writes.data(), 0, nullptr);

    const std::vector<VkDescriptorSetLayout> set_layouts{desc_set_layout_};
    const auto load_stage = [&](VkShader& shader, VkPipelineWrapper& pipe, const std::string& file) {
        if (!shader.load_from_file(device_, shader_dir + "/" + file)) {
            AQUA_LOG_WARN("SphSolver", "Shader not loaded yet: ", shader_dir, "/", file);
            return false;
        }
        return pipe.create_compute(device_, shader.handle(), set_layouts);
    };

    const bool ok_hash = load_stage(hash_shader_, hash_pipeline_, "spatial_hash.comp.spv");
    const bool ok_dens = load_stage(density_shader_, density_pipeline_, "density_pressure.comp.spv");
    const bool ok_forc = load_stage(forces_shader_, forces_pipeline_, "forces.comp.spv");
    const bool ok_intg = load_stage(integrate_shader_, integrate_pipeline_, "integrate.comp.spv");

    gpu_initialized_ = (ok_hash && ok_dens && ok_forc && ok_intg);
    if (gpu_initialized_) {
        AQUA_LOG_INFO("SphSolver", "GPU compute pipelines initialized (", max_particles, " max particles)");
    }
    return gpu_initialized_;
}

void SphSolver::shutdown_gpu() {
    hash_pipeline_.destroy();
    density_pipeline_.destroy();
    forces_pipeline_.destroy();
    integrate_pipeline_.destroy();

    hash_shader_.destroy();
    density_shader_.destroy();
    forces_shader_.destroy();
    integrate_shader_.destroy();

    if (device_ != VK_NULL_HANDLE) {
        if (desc_pool_ != VK_NULL_HANDLE) {
            vkDestroyDescriptorPool(device_, desc_pool_, nullptr);
            desc_pool_ = VK_NULL_HANDLE;
            desc_set_ = VK_NULL_HANDLE;
        }
        if (desc_set_layout_ != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(device_, desc_set_layout_, nullptr);
            desc_set_layout_ = VK_NULL_HANDLE;
        }
    }

    particle_buffer_.destroy();
    params_buffer_.destroy();
    cell_counts_buffer_.destroy();
    cell_indices_buffer_.destroy();

    device_ = VK_NULL_HANDLE;
    gpu_initialized_ = false;
}

void SphSolver::upload_particles(const ParticleSystem& particles) {
    if (!particle_buffer_.handle() || particles.count() == 0) return;
    const u32 count = std::min(particles.count(), gpu_max_particles_);
    particle_buffer_.upload(particles.particles().data(),
                            static_cast<VkDeviceSize>(count) * sizeof(SimParticle));
}

void SphSolver::update_params_gpu(u32 particle_count, f32 dt) {
    params_.particle_count = particle_count;
    params_.gravity.w = dt;
    if (params_buffer_.handle()) {
        params_buffer_.upload(&params_, sizeof(SphParams));
    }
}

void SphSolver::record_compute_pass(VkCommandBuffer cmd, u32 particle_count) {
    if (!gpu_initialized_ || particle_count == 0) return;

    const u32 groups = div_ceil(particle_count, kWorkgroupSize);

    auto memory_barrier = [&]() {
        VkMemoryBarrier barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
        vkCmdPipelineBarrier(cmd,
                             VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                             VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                             0, 1, &barrier, 0, nullptr, 0, nullptr);
    };

    // Clear spatial hash cell counts before hashing
    vkCmdFillBuffer(cmd, cell_counts_buffer_.handle(), 0,
                    static_cast<VkDeviceSize>(params_.grid_table_size) * sizeof(u32), 0);
    memory_barrier();

    // 1. Spatial hashing
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, hash_pipeline_.handle());
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, hash_pipeline_.layout(),
                            0, 1, &desc_set_, 0, nullptr);
    vkCmdDispatch(cmd, groups, 1, 1);
    memory_barrier();

    // 2. Density & pressure
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, density_pipeline_.handle());
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, density_pipeline_.layout(),
                            0, 1, &desc_set_, 0, nullptr);
    vkCmdDispatch(cmd, groups, 1, 1);
    memory_barrier();

    // 3. Forces (pressure gradient, viscosity, surface tension, gravity, foam)
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, forces_pipeline_.handle());
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, forces_pipeline_.layout(),
                            0, 1, &desc_set_, 0, nullptr);
    vkCmdDispatch(cmd, groups, 1, 1);
    memory_barrier();

    // 4. Integration & boundary clamping
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, integrate_pipeline_.handle());
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, integrate_pipeline_.layout(),
                            0, 1, &desc_set_, 0, nullptr);
    vkCmdDispatch(cmd, groups, 1, 1);
    memory_barrier();
}

} // namespace aqua
