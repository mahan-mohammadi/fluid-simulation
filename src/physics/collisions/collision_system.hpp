#pragma once

#include "core/types.hpp"
#include "physics/particles/particle_system.hpp"
#include <vector>
#include <string_view>

namespace aqua {

enum class RigidMaterial : u32 {
    Wood = 0,
    Metal,
    Plastic,
    Rubber,
    Stone,
};

struct MaterialProperties {
    RigidMaterial material{RigidMaterial::Wood};
    f32 density{650.0f};     // kg/m^3
    f32 restitution{0.35f};  // bounce factor [0, 1]
    f32 friction{0.5f};      // Coulomb friction coefficient
    f32 drag_coeff{0.47f};   // hydrodynamic drag coefficient
};

[[nodiscard]] MaterialProperties get_material_properties(RigidMaterial material) noexcept;
[[nodiscard]] std::string_view material_name(RigidMaterial material) noexcept;

enum class ColliderShape : u32 {
    Plane = 0,
    Sphere,
    Box,
    Cylinder,
};

struct Collider {
    u32 id{0};
    ColliderShape shape{ColliderShape::Sphere};
    RigidMaterial material{RigidMaterial::Wood};
    bool is_static{true};

    Vec3 position{0.0f};
    Vec3 normal{0.0f, 1.0f, 0.0f}; // Used for Plane (unit normal) and Cylinder axis
    Vec3 extents{0.25f, 0.25f, 0.25f}; // Sphere: x=radius; Box: half-extents; Cylinder: x=radius, y=half-height

    Vec3 velocity{0.0f};
    Vec3 angular_velocity{0.0f};
    Quat orientation{1.0f, 0.0f, 0.0f, 0.0f};

    f32 mass{1.0f};
    f32 restitution{0.35f};
    f32 friction{0.4f};
    f32 drag_coeff{0.47f};

    // Accumulated two-way fluid interaction force/torque for the current step
    Vec3 fluid_force{0.0f};
    Vec3 fluid_torque{0.0f};

    [[nodiscard]] f32 volume() const noexcept;
};

struct CollisionQuery {
    bool hit{false};
    f32 signed_distance{0.0f};
    Vec3 normal{0.0f, 1.0f, 0.0f};
    Vec3 contact_point{0.0f};
};

class CollisionSystem {
public:
    CollisionSystem() = default;
    explicit CollisionSystem(const AABB& domain_bounds);

    void set_domain_bounds(const AABB& bounds) noexcept { domain_bounds_ = bounds; }
    [[nodiscard]] const AABB& domain_bounds() const noexcept { return domain_bounds_; }

    void set_boundary_restitution(f32 e) noexcept { boundary_restitution_ = e; }
    void set_boundary_friction(f32 mu) noexcept { boundary_friction_ = mu; }
    [[nodiscard]] f32 boundary_restitution() const noexcept { return boundary_restitution_; }
    [[nodiscard]] f32 boundary_friction() const noexcept { return boundary_friction_; }

    u32 add_collider(const Collider& collider);
    bool remove_collider(u32 id);
    void clear_colliders();

    [[nodiscard]] std::vector<Collider>& colliders() noexcept { return colliders_; }
    [[nodiscard]] const std::vector<Collider>& colliders() const noexcept { return colliders_; }
    [[nodiscard]] Collider* find_collider(u32 id) noexcept;
    [[nodiscard]] const Collider* find_collider(u32 id) const noexcept;

    [[nodiscard]] CollisionQuery query_point(const Collider& collider, const Vec3& point) const noexcept;

    // Resolve a particle against the domain box
    void resolve_domain(SimParticle& particle) const noexcept;

    // Resolve a particle against all colliders, applying buoyancy/drag and
    // accumulating opposite reaction impulses on dynamic rigid bodies.
    void resolve_particle(SimParticle& particle, f32 dt, f32 rest_density);

    // Clear accumulated fluid forces on dynamic colliders before a new step
    void begin_step() noexcept;

    // Step dynamic rigid bodies using gravity, buoyancy, drag, and accumulated fluid forces
    void step_rigid_bodies(f32 dt, const Vec3& gravity, f32 fluid_density);

private:
    AABB domain_bounds_{Vec3{-1.0f, 0.0f, -1.0f}, Vec3{1.0f, 2.0f, 1.0f}};
    f32 boundary_restitution_{0.3f};
    f32 boundary_friction_{0.15f};
    std::vector<Collider> colliders_{};
    u32 next_collider_id_{1};
};

} // namespace aqua
