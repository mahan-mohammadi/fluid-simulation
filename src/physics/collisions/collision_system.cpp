#include "physics/collisions/collision_system.hpp"
#include <algorithm>
#include <cmath>

namespace aqua {

namespace {
constexpr f32 kPi = 3.14159265358979323846f;
constexpr f32 kEps = 1e-6f;
} // namespace

MaterialProperties get_material_properties(RigidMaterial material) noexcept {
    switch (material) {
        case RigidMaterial::Wood:
            return MaterialProperties{RigidMaterial::Wood, 650.0f, 0.35f, 0.50f, 0.55f};
        case RigidMaterial::Metal:
            return MaterialProperties{RigidMaterial::Metal, 7800.0f, 0.45f, 0.30f, 0.47f};
        case RigidMaterial::Plastic:
            return MaterialProperties{RigidMaterial::Plastic, 950.0f, 0.40f, 0.35f, 0.50f};
        case RigidMaterial::Rubber:
            return MaterialProperties{RigidMaterial::Rubber, 1100.0f, 0.78f, 0.85f, 0.60f};
        case RigidMaterial::Stone:
            return MaterialProperties{RigidMaterial::Stone, 2600.0f, 0.25f, 0.65f, 0.65f};
    }
    return get_material_properties(RigidMaterial::Wood);
}

std::string_view material_name(RigidMaterial material) noexcept {
    switch (material) {
        case RigidMaterial::Wood:    return "Wood";
        case RigidMaterial::Metal:   return "Metal";
        case RigidMaterial::Plastic: return "Plastic";
        case RigidMaterial::Rubber:  return "Rubber";
        case RigidMaterial::Stone:   return "Stone";
    }
    return "Unknown";
}

f32 Collider::volume() const noexcept {
    switch (shape) {
        case ColliderShape::Plane:
            return 0.0f;
        case ColliderShape::Sphere: {
            const f32 r = std::max(extents.x, 0.0f);
            return (4.0f / 3.0f) * kPi * r * r * r;
        }
        case ColliderShape::Box:
            return std::max(0.0f, 8.0f * extents.x * extents.y * extents.z);
        case ColliderShape::Cylinder: {
            const f32 r = std::max(extents.x, 0.0f);
            const f32 h = std::max(extents.y, 0.0f) * 2.0f;
            return kPi * r * r * h;
        }
    }
    return 0.0f;
}

CollisionSystem::CollisionSystem(const AABB& domain_bounds)
    : domain_bounds_(domain_bounds) {}

u32 CollisionSystem::add_collider(const Collider& collider) {
    Collider c = collider;
    c.id = next_collider_id_++;
    if (glm::length(c.normal) > kEps) {
        c.normal = glm::normalize(c.normal);
    } else {
        c.normal = Vec3{0.0f, 1.0f, 0.0f};
    }

    const MaterialProperties mat = get_material_properties(c.material);
    if (c.mass <= 0.0f && !c.is_static) {
        const f32 vol = c.volume();
        c.mass = std::max(mat.density * vol, 0.01f);
    }
    c.restitution = mat.restitution;
    c.friction = mat.friction;
    c.drag_coeff = mat.drag_coeff;
    c.fluid_force = Vec3{0.0f};
    c.fluid_torque = Vec3{0.0f};

    colliders_.push_back(c);
    return c.id;
}

bool CollisionSystem::remove_collider(u32 id) {
    auto it = std::find_if(colliders_.begin(), colliders_.end(),
                           [id](const Collider& c) { return c.id == id; });
    if (it == colliders_.end()) {
        return false;
    }
    colliders_.erase(it);
    return true;
}

void CollisionSystem::clear_colliders() {
    colliders_.clear();
}

Collider* CollisionSystem::find_collider(u32 id) noexcept {
    auto it = std::find_if(colliders_.begin(), colliders_.end(),
                           [id](const Collider& c) { return c.id == id; });
    return (it != colliders_.end()) ? &(*it) : nullptr;
}

const Collider* CollisionSystem::find_collider(u32 id) const noexcept {
    auto it = std::find_if(colliders_.begin(), colliders_.end(),
                           [id](const Collider& c) { return c.id == id; });
    return (it != colliders_.end()) ? &(*it) : nullptr;
}

CollisionQuery CollisionSystem::query_point(const Collider& c, const Vec3& point) const noexcept {
    CollisionQuery q{};
    const Vec3 rel = point - c.position;

    switch (c.shape) {
        case ColliderShape::Plane: {
            const f32 d = glm::dot(rel, c.normal);
            q.signed_distance = d;
            q.normal = c.normal;
            q.contact_point = point - c.normal * d;
            q.hit = (d < 0.0f);
            break;
        }
        case ColliderShape::Sphere: {
            const f32 radius = c.extents.x;
            const f32 dist = glm::length(rel);
            q.signed_distance = dist - radius;
            q.normal = (dist > kEps) ? (rel / dist) : Vec3{0.0f, 1.0f, 0.0f};
            q.contact_point = c.position + q.normal * radius;
            q.hit = (q.signed_distance < 0.0f);
            break;
        }
        case ColliderShape::Box: {
            const Vec3 half = c.extents;
            const Vec3 d = glm::abs(rel) - half;
            const f32 outside_dist = glm::length(glm::max(d, Vec3{0.0f}));
            const f32 inside_dist = std::min(std::max(d.x, std::max(d.y, d.z)), 0.0f);
            q.signed_distance = outside_dist + inside_dist;
            q.hit = (q.signed_distance < 0.0f);

            if (q.hit) {
                // Push out along the axis of minimum penetration
                const Vec3 pen = half - glm::abs(rel);
                if (pen.x <= pen.y && pen.x <= pen.z) {
                    q.normal = Vec3{(rel.x >= 0.0f) ? 1.0f : -1.0f, 0.0f, 0.0f};
                    q.contact_point = Vec3{c.position.x + q.normal.x * half.x, point.y, point.z};
                } else if (pen.y <= pen.x && pen.y <= pen.z) {
                    q.normal = Vec3{0.0f, (rel.y >= 0.0f) ? 1.0f : -1.0f, 0.0f};
                    q.contact_point = Vec3{point.x, c.position.y + q.normal.y * half.y, point.z};
                } else {
                    q.normal = Vec3{0.0f, 0.0f, (rel.z >= 0.0f) ? 1.0f : -1.0f};
                    q.contact_point = Vec3{point.x, point.y, c.position.z + q.normal.z * half.z};
                }
            } else {
                const Vec3 clamped = glm::clamp(rel, -half, half);
                const Vec3 diff = rel - clamped;
                const f32 len = glm::length(diff);
                q.normal = (len > kEps) ? (diff / len) : Vec3{0.0f, 1.0f, 0.0f};
                q.contact_point = c.position + clamped;
            }
            break;
        }
        case ColliderShape::Cylinder: {
            const f32 radius = c.extents.x;
            const f32 half_h = c.extents.y;
            const f32 y_dist = glm::dot(rel, c.normal);
            const Vec3 radial = rel - c.normal * y_dist;
            const f32 r_dist = glm::length(radial);

            const f32 d_r = r_dist - radius;
            const f32 d_y = std::abs(y_dist) - half_h;
            const f32 outside = glm::length(Vec2{std::max(d_r, 0.0f), std::max(d_y, 0.0f)});
            const f32 inside = std::min(std::max(d_r, d_y), 0.0f);
            q.signed_distance = outside + inside;
            q.hit = (q.signed_distance < 0.0f);

            const Vec3 r_dir = (r_dist > kEps) ? (radial / r_dist) : Vec3{1.0f, 0.0f, 0.0f};
            if (q.hit) {
                if (std::abs(d_y) < std::abs(d_r)) {
                    const f32 s = (y_dist >= 0.0f) ? 1.0f : -1.0f;
                    q.normal = c.normal * s;
                    q.contact_point = point - c.normal * (y_dist - s * half_h);
                } else {
                    q.normal = r_dir;
                    q.contact_point = c.position + c.normal * y_dist + r_dir * radius;
                }
            } else {
                q.normal = (d_y > d_r)
                    ? (c.normal * ((y_dist >= 0.0f) ? 1.0f : -1.0f))
                    : r_dir;
                q.contact_point = c.position + c.normal * std::clamp(y_dist, -half_h, half_h)
                                + r_dir * std::min(r_dist, radius);
            }
            break;
        }
    }
    return q;
}

void CollisionSystem::resolve_domain(SimParticle& particle) const noexcept {
    Vec3 pos{particle.position};
    Vec3 vel{particle.velocity};
    const f32 e = boundary_restitution_;
    const f32 mu = boundary_friction_;

    auto clamp_axis = [&](int axis, f32 lo, f32 hi) {
        if (pos[axis] < lo) {
            pos[axis] = lo;
            if (vel[axis] < 0.0f) {
                vel[axis] = -vel[axis] * e;
                for (int t = 0; t < 3; ++t) {
                    if (t != axis) vel[t] *= (1.0f - mu);
                }
            }
        } else if (pos[axis] > hi) {
            pos[axis] = hi;
            if (vel[axis] > 0.0f) {
                vel[axis] = -vel[axis] * e;
                for (int t = 0; t < 3; ++t) {
                    if (t != axis) vel[t] *= (1.0f - mu);
                }
            }
        }
    };

    clamp_axis(0, domain_bounds_.min.x, domain_bounds_.max.x);
    clamp_axis(1, domain_bounds_.min.y, domain_bounds_.max.y);
    clamp_axis(2, domain_bounds_.min.z, domain_bounds_.max.z);

    particle.position = Vec4{pos, particle.position.w};
    particle.velocity = Vec4{vel, glm::length(vel)};
}

void CollisionSystem::resolve_particle(SimParticle& particle, f32 dt, f32 /*rest_density*/) {
    if (dt <= 0.0f) return;

    Vec3 pos{particle.position};
    Vec3 vel{particle.velocity};
    const f32 inv_mass = particle.position.w;
    const f32 p_mass = (inv_mass > kEps) ? (1.0f / inv_mass) : 1.0f;

    for (auto& c : colliders_) {
        const CollisionQuery q = query_point(c, pos);
        if (!q.hit) continue;

        pos = q.contact_point + q.normal * 1e-4f;

        const Vec3 rel_vel = vel - c.velocity;
        const f32 vn = glm::dot(rel_vel, q.normal);
        if (vn < 0.0f) {
            const Vec3 vt = rel_vel - q.normal * vn;
            const Vec3 new_rel = -q.normal * (vn * c.restitution) + vt * (1.0f - c.friction);
            const Vec3 new_vel = c.velocity + new_rel;

            // Two-way fluid-solid coupling: accumulate reaction force on dynamic collider
            if (!c.is_static && inv_mass > kEps) {
                const Vec3 impulse = (vel - new_vel) * p_mass;
                const Vec3 force = impulse / dt;
                c.fluid_force += force;
                c.fluid_torque += glm::cross(q.contact_point - c.position, force);
            }

            vel = new_vel;
        }
    }

    particle.position = Vec4{pos, inv_mass};
    particle.velocity = Vec4{vel, glm::length(vel)};
}

void CollisionSystem::begin_step() noexcept {
    for (auto& c : colliders_) {
        c.fluid_force = Vec3{0.0f};
        c.fluid_torque = Vec3{0.0f};
    }
}

void CollisionSystem::step_rigid_bodies(f32 dt, const Vec3& gravity, f32 fluid_density) {
    if (dt <= 0.0f) return;

    for (auto& c : colliders_) {
        if (c.is_static || c.mass <= kEps) continue;

        const f32 vol = c.volume();
        // Simple Archimedes buoyancy approximation using submerged height fraction
        const f32 half_h = (c.shape == ColliderShape::Box) ? c.extents.y : c.extents.x;
        const f32 bottom_y = c.position.y - half_h;
        const f32 water_level = (domain_bounds_.min.y + domain_bounds_.max.y) * 0.35f;
        const f32 submerged = std::clamp((water_level - bottom_y) / std::max(2.0f * half_h, kEps), 0.0f, 1.0f);

        const Vec3 gravity_force = gravity * c.mass;
        const Vec3 buoyancy_force = -gravity * (fluid_density * vol * submerged);
        const f32 speed = glm::length(c.velocity);
        const Vec3 drag_force = -c.velocity * (0.5f * fluid_density * c.drag_coeff * submerged * speed * std::max(half_h * half_h, 0.01f));

        const Vec3 total_force = gravity_force + buoyancy_force + drag_force + c.fluid_force;
        const Vec3 accel = total_force / c.mass;
        c.velocity += accel * dt;
        c.velocity *= std::max(0.0f, 1.0f - 0.1f * dt); // gentle damping for stability
        c.position += c.velocity * dt;

        // Simple domain floor/wall clamping for rigid bodies
        const f32 pad = half_h;
        if (c.position.y - pad < domain_bounds_.min.y) {
            c.position.y = domain_bounds_.min.y + pad;
            if (c.velocity.y < 0.0f) c.velocity.y = -c.velocity.y * c.restitution;
        }
        if (c.position.y + pad > domain_bounds_.max.y) {
            c.position.y = domain_bounds_.max.y - pad;
            if (c.velocity.y > 0.0f) c.velocity.y = -c.velocity.y * c.restitution;
        }
        c.position.x = std::clamp(c.position.x, domain_bounds_.min.x + pad, domain_bounds_.max.x - pad);
        c.position.z = std::clamp(c.position.z, domain_bounds_.min.z + pad, domain_bounds_.max.z - pad);

        // Simple angular damping
        const f32 inertia = std::max(0.4f * c.mass * pad * pad, 1e-4f);
        c.angular_velocity += (c.fluid_torque / inertia) * dt;
        c.angular_velocity *= std::max(0.0f, 1.0f - 0.5f * dt);
    }
}

} // namespace aqua
