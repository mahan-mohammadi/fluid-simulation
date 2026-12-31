#include <gtest/gtest.h>

#include "core/config.hpp"
#include "physics/collisions/collision_system.hpp"
#include "physics/particles/particle_system.hpp"
#include "physics/solvers/sph_solver.hpp"
#include "scenes/scene_manager.hpp"

#include <cmath>

using namespace aqua;

TEST(PhysicsTest, MassConservation) {
    ParticleSystem particles(128);
    CollisionSystem collisions(AABB{Vec3{-1.0f, 0.0f, -1.0f}, Vec3{1.0f, 2.0f, 1.0f}});
    SphSolver solver;

    SimConfig cfg{};
    cfg.gravity = Vec3{0.0f, -9.81f, 0.0f};
    solver.configure(cfg, SolverMode::WCSPH);

    const f32 mass = 0.02f;
    particles.spawn_block(Vec3{-0.1f, 0.3f, -0.1f}, Vec3{0.1f, 0.5f, 0.1f}, 0.06f, Vec3{0.0f}, mass);
    ASSERT_GT(particles.count(), 0u);

    auto total_mass = [&]() -> f64 {
        f64 sum = 0.0;
        for (const auto& p : particles.particles()) {
            EXPECT_GT(p.position.w, 0.0f);
            sum += 1.0 / static_cast<f64>(p.position.w);
        }
        return sum;
    };

    const f64 initial_mass = total_mass();
    const u32 initial_count = particles.count();

    for (int i = 0; i < 10; ++i) {
        solver.step_cpu(particles, collisions, 1.0f / 120.0f);
    }

    EXPECT_EQ(particles.count(), initial_count);
    EXPECT_NEAR(total_mass(), initial_mass, 1e-4);
}

TEST(PhysicsTest, GravityAcceleration) {
    ParticleSystem particles(16);
    CollisionSystem collisions(AABB{Vec3{-2.0f, 0.0f, -2.0f}, Vec3{2.0f, 5.0f, 2.0f}});
    SphSolver solver;

    SimConfig cfg{};
    cfg.gravity = Vec3{0.0f, -9.81f, 0.0f};
    solver.configure(cfg, SolverMode::WCSPH);

    const Vec3 start{0.0f, 3.0f, 0.0f};
    particles.spawn_particle(start, Vec3{0.0f}, 1.0f);

    const f32 dt = 1.0f / 60.0f;
    solver.step_cpu(particles, collisions, dt);

    const auto& p = particles.particles()[0];
    EXPECT_LT(p.velocity.y, 0.0f);
    EXPECT_LT(p.position.y, start.y);
}

TEST(PhysicsTest, DensityAndPressureComputation) {
    ParticleSystem isolated(8);
    ParticleSystem cluster(64);
    CollisionSystem collisions(AABB{Vec3{-1.0f, 0.0f, -1.0f}, Vec3{1.0f, 2.0f, 1.0f}});
    SphSolver solver;

    SimConfig cfg{};
    cfg.smoothing_radius = 0.08f;
    cfg.rest_density = 1000.0f;
    cfg.stiffness = 50.0f;
    solver.configure(cfg, SolverMode::WCSPH);

    isolated.spawn_particle(Vec3{0.0f, 1.0f, 0.0f}, Vec3{0.0f}, 0.02f);
    cluster.spawn_block(Vec3{-0.06f, 0.94f, -0.06f}, Vec3{0.06f, 1.06f, 0.06f}, 0.03f, Vec3{0.0f}, 0.02f);
    ASSERT_GT(cluster.count(), 1u);

    solver.step_cpu(isolated, collisions, 0.001f);
    solver.step_cpu(cluster, collisions, 0.001f);

    const f32 iso_density = isolated.particles()[0].state.x;
    f32 max_cluster_density = 0.0f;
    for (const auto& p : cluster.particles()) {
        max_cluster_density = std::max(max_cluster_density, p.state.x);
    }

    EXPECT_GT(iso_density, 0.0f);
    EXPECT_GT(max_cluster_density, iso_density);
}

TEST(PhysicsTest, DomainAndSdfCollisionResponse) {
    const AABB bounds{Vec3{-1.0f, 0.0f, -1.0f}, Vec3{1.0f, 2.0f, 1.0f}};
    CollisionSystem collisions(bounds);

    // Domain clamping
    SimParticle p{};
    p.position = Vec4{1.5f, -0.25f, -1.4f, 1.0f};
    p.velocity = Vec4{2.0f, -3.0f, -1.0f, 0.0f};
    collisions.resolve_domain(p);

    EXPECT_LE(p.position.x, bounds.max.x);
    EXPECT_GE(p.position.y, bounds.min.y);
    EXPECT_GE(p.position.z, bounds.min.z);
    EXPECT_LE(p.velocity.x, 0.0f);
    EXPECT_GE(p.velocity.y, 0.0f);
    EXPECT_GE(p.velocity.z, 0.0f);

    // Sphere SDF
    Collider sphere{};
    sphere.shape = ColliderShape::Sphere;
    sphere.position = Vec3{0.0f, 0.5f, 0.0f};
    sphere.extents = Vec3{0.25f};
    const auto s_in = collisions.query_point(sphere, Vec3{0.0f, 0.6f, 0.0f});
    const auto s_out = collisions.query_point(sphere, Vec3{0.0f, 1.0f, 0.0f});
    EXPECT_TRUE(s_in.hit);
    EXPECT_LT(s_in.signed_distance, 0.0f);
    EXPECT_FALSE(s_out.hit);
    EXPECT_GT(s_out.signed_distance, 0.0f);

    // Plane SDF
    Collider plane{};
    plane.shape = ColliderShape::Plane;
    plane.position = Vec3{0.0f, 0.0f, 0.0f};
    plane.normal = Vec3{0.0f, 1.0f, 0.0f};
    const auto pl_below = collisions.query_point(plane, Vec3{0.0f, -0.1f, 0.0f});
    EXPECT_TRUE(pl_below.hit);
    EXPECT_NEAR(pl_below.signed_distance, -0.1f, 1e-5f);

    // Box SDF
    Collider box{};
    box.shape = ColliderShape::Box;
    box.position = Vec3{0.0f, 0.5f, 0.0f};
    box.extents = Vec3{0.5f, 0.5f, 0.5f};
    EXPECT_TRUE(collisions.query_point(box, Vec3{0.0f, 0.5f, 0.0f}).hit);
    EXPECT_FALSE(collisions.query_point(box, Vec3{1.0f, 0.5f, 0.0f}).hit);

    // Cylinder SDF
    Collider cyl{};
    cyl.shape = ColliderShape::Cylinder;
    cyl.position = Vec3{0.0f, 0.5f, 0.0f};
    cyl.normal = Vec3{0.0f, 1.0f, 0.0f};
    cyl.extents = Vec3{0.25f, 0.5f, 0.0f};
    EXPECT_TRUE(collisions.query_point(cyl, Vec3{0.1f, 0.5f, 0.0f}).hit);
    EXPECT_FALSE(collisions.query_point(cyl, Vec3{0.5f, 0.5f, 0.0f}).hit);
}

TEST(PhysicsTest, BuoyancyWoodFloatsStoneAndMetalSink) {
    const f32 water_density = 1000.0f;
    const Vec3 gravity{0.0f, -9.81f, 0.0f};
    CollisionSystem collisions(AABB{Vec3{-2.0f, -2.0f, -2.0f}, Vec3{2.0f, 2.0f, 2.0f}});

    auto add_sphere = [&](RigidMaterial mat) {
        const auto props = get_material_properties(mat);
        Collider c{};
        c.shape = ColliderShape::Sphere;
        c.material = mat;
        c.is_static = false;
        c.position = Vec3{0.0f, -0.5f, 0.0f};
        c.extents = Vec3{0.2f};
        c.mass = props.density * c.volume();
        c.drag_coeff = props.drag_coeff;
        return collisions.add_collider(c);
    };

    const u32 wood_id = add_sphere(RigidMaterial::Wood);
    const u32 stone_id = add_sphere(RigidMaterial::Stone);
    const u32 metal_id = add_sphere(RigidMaterial::Metal);

    collisions.begin_step();
    for (int i = 0; i < 10; ++i) {
        collisions.step_rigid_bodies(0.01f, gravity, water_density);
    }

    const auto* wood = collisions.find_collider(wood_id);
    const auto* stone = collisions.find_collider(stone_id);
    const auto* metal = collisions.find_collider(metal_id);
    ASSERT_NE(wood, nullptr);
    ASSERT_NE(stone, nullptr);
    ASSERT_NE(metal, nullptr);

    EXPECT_GT(wood->velocity.y, 0.0f);
    EXPECT_LT(stone->velocity.y, 0.0f);
    EXPECT_LT(metal->velocity.y, 0.0f);
}

TEST(PhysicsTest, AdaptiveCflTimestep) {
    SphSolver solver;
    SimConfig cfg{};
    cfg.smoothing_radius = 0.05f;
    solver.configure(cfg, SolverMode::WCSPH);

    ParticleSystem slow(8);
    slow.spawn_particle(Vec3{0.0f, 1.0f, 0.0f}, Vec3{0.5f, 0.0f, 0.0f}, 0.02f);

    ParticleSystem fast(8);
    fast.spawn_particle(Vec3{0.0f, 1.0f, 0.0f}, Vec3{25.0f, 0.0f, 0.0f}, 0.02f);

    const f32 max_dt = 0.016f;
    const f32 dt_slow = solver.compute_cfl_dt(slow, max_dt);
    const f32 dt_fast = solver.compute_cfl_dt(fast, max_dt);

    EXPECT_GT(dt_slow, 0.0f);
    EXPECT_LE(dt_slow, max_dt);
    EXPECT_GT(dt_fast, 0.0f);
    EXPECT_LT(dt_fast, dt_slow);
}

TEST(PhysicsTest, QualityPresets) {
    const QualityPreset presets[] = {
        QualityPreset::Low,
        QualityPreset::Medium,
        QualityPreset::High,
        QualityPreset::Ultra,
        QualityPreset::Experimental,
    };

    u32 prev_max = 0;
    for (auto preset : presets) {
        const auto s = get_quality_settings(preset);
        EXPECT_GT(s.max_particles, prev_max);
        EXPECT_GT(s.smoothing_radius, 0.0f);
        EXPECT_GT(s.particle_spacing, 0.0f);
        EXPECT_GE(s.substeps, 1u);
        EXPECT_FALSE(quality_preset_name(preset).empty());
        prev_max = s.max_particles;
    }
}

TEST(SceneTest, AllSevenScenesValid) {
    SceneManager manager;
    ASSERT_EQ(manager.scene_count(), 7u);

    for (usize i = 0; i < manager.scene_count(); ++i) {
        ASSERT_TRUE(manager.select_scene(i));
        const auto& scene = manager.current_scene();
        EXPECT_FALSE(scene.name.empty());
        EXPECT_FALSE(scene.code.empty());
        EXPECT_GT(scene.sim.rest_density, 0.0f);
        EXPECT_GT(scene.sim.smoothing_radius, 0.0f);
        EXPECT_FALSE(scene.camera_presets.empty());
    }
}
