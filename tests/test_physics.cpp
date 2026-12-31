#include <gtest/gtest.h>

#include "camera/camera.hpp"
#include "core/config.hpp"
#include "physics/analysis/probe_exporter.hpp"
#include "physics/collisions/collision_system.hpp"
#include "physics/particles/particle_system.hpp"
#include "physics/solvers/sph_solver.hpp"
#include "rendering/environment/procedural_geometry.hpp"
#include "rendering/lighting/lighting_presets.hpp"
#include "rendering/scientific/colormaps.hpp"
#include "rendering/surface/surface_reconstructor.hpp"
#include "scenes/scene_manager.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>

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

TEST(SceneTest, AllEightScientificExperimentsValid) {
    SceneManager manager;
    ASSERT_EQ(manager.scene_count(), 8u);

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

TEST(ScientificTest, ColormapsRangeAndEndpoints) {
    using rendering::Colormap;
    const Colormap maps[] = {
        Colormap::Viridis,
        Colormap::Inferno,
        Colormap::Plasma,
        Colormap::Coolwarm,
    };

    for (auto m : maps) {
        EXPECT_FALSE(rendering::colormap_name(m).empty());
        for (f32 t : {-0.5f, 0.0f, 0.25f, 0.5f, 0.75f, 1.0f, 1.5f}) {
            const Vec3 c = rendering::sample_colormap(m, t);
            EXPECT_GE(c.r, 0.0f);
            EXPECT_LE(c.r, 1.0f);
            EXPECT_GE(c.g, 0.0f);
            EXPECT_LE(c.g, 1.0f);
            EXPECT_GE(c.b, 0.0f);
            EXPECT_LE(c.b, 1.0f);
        }
    }
    EXPECT_FLOAT_EQ(rendering::normalize_scalar(2.5f, 0.0f, 5.0f), 0.5f);
    EXPECT_FLOAT_EQ(rendering::normalize_scalar(10.0f, 0.0f, 5.0f), 1.0f);
}

TEST(AnalysisTest, ProbesTimeSeriesCsvAndAnalyticalValidators) {
    ParticleSystem particles(16);
    particles.spawn_particle(Vec3{0.0f, 0.5f, 0.0f}, Vec3{1.0f, 0.0f, 0.0f}, 0.5f);
    particles.spawn_particle(Vec3{0.02f, 0.5f, 0.0f}, Vec3{3.0f, 0.0f, 0.0f}, 0.5f);

    PointProbe pp{"center", Vec3{0.01f, 0.5f, 0.0f}, 0.1f};
    const ProbeReading r = sample_point_probe(particles, pp);
    EXPECT_EQ(r.sample_count, 2u);
    EXPECT_NEAR(r.velocity.x, 2.0f, 1e-4f);

    LineProbe lp{"vertical", Vec3{0.0f, 0.0f, 0.0f}, Vec3{0.0f, 1.0f, 0.0f}, 5, 0.1f};
    const auto profile = sample_line_probe(particles, lp);
    EXPECT_EQ(profile.size(), 5u);

    const TimeSeriesSample ts = record_time_series_sample(particles, 0.1f, 1.0f, 1000.0f);
    EXPECT_NEAR(ts.total_mass, 1.0f, 1e-4f);
    EXPECT_NEAR(ts.mass_error_pct, 0.0f, 1e-4f);

    const std::string csv_path = "/tmp/aqua_test_ts.csv";
    ASSERT_TRUE(export_csv(csv_path, {ts}));
    std::ifstream ifs(csv_path);
    EXPECT_TRUE(ifs.good());
    std::remove(csv_path.c_str());

    // Analytical validators
    EXPECT_NEAR(analytical_hydrostatic_pressure(0.0f, 1.0f, 1000.0f, 9.81f), 9810.0f, 1e-2f);
    EXPECT_NEAR(analytical_hydrostatic_pressure(1.5f, 1.0f, 1000.0f, 9.81f), 0.0f, 1e-5f);

    EXPECT_NEAR(analytical_couette_velocity(0.0f, 1.0f, 2.0f), 0.0f, 1e-5f);
    EXPECT_NEAR(analytical_couette_velocity(0.5f, 1.0f, 2.0f), 1.0f, 1e-5f);
    EXPECT_NEAR(analytical_couette_velocity(1.0f, 1.0f, 2.0f), 2.0f, 1e-5f);

    EXPECT_NEAR(analytical_poiseuille_velocity(0.0f, 1.0f, -1.0f, 1.0f), 0.0f, 1e-5f);
    EXPECT_GT(analytical_poiseuille_velocity(0.5f, 1.0f, -1.0f, 1.0f), 0.0f);

    EXPECT_NEAR(compute_l2_error({1.0f, 2.0f, 3.0f}, {1.0f, 2.0f, 3.0f}), 0.0f, 1e-6f);
    EXPECT_GT(compute_l2_error({1.0f, 2.0f, 4.0f}, {1.0f, 2.0f, 3.0f}), 0.0f);
}

TEST(RenderingTest, LightingPresetsValid) {
    using rendering::LightingPreset;
    const LightingPreset presets[] = {
        LightingPreset::Laboratory,
        LightingPreset::NeutralScientific,
        LightingPreset::OutdoorDaylight,
        LightingPreset::Studio,
        LightingPreset::DramaticLowKey,
    };

    for (auto p : presets) {
        EXPECT_FALSE(rendering::lighting_preset_name(p).empty());
        const auto cfg = rendering::make_lighting_config(p);
        EXPECT_NEAR(glm::length(cfg.key_light_dir), 1.0f, 1e-4f);
        EXPECT_GT(cfg.key_light_intensity, 0.0f);
        EXPECT_GT(cfg.exposure, 0.0f);
    }
}

TEST(RenderingTest, ProceduralEnvironmentsValid) {
    auto check_meshes = [](const std::vector<rendering::MeshData>& meshes) {
        ASSERT_FALSE(meshes.empty());
        for (const auto& m : meshes) {
            EXPECT_FALSE(m.vertices.empty());
            EXPECT_FALSE(m.indices.empty());
            EXPECT_EQ(m.indices.size() % 3, 0u);
            for (u32 idx : m.indices) {
                EXPECT_LT(idx, static_cast<u32>(m.vertices.size()));
            }
        }
    };

    check_meshes(rendering::generate_dam_break_flume());
    check_meshes(rendering::generate_glass_tank());
    check_meshes(rendering::generate_channel_with_obstacles());
}

TEST(CameraTest, ProjectionModesViewPresetsAndFitToBounds) {
    Camera cam;
    cam.set_projection_mode(ProjectionMode::Perspective);
    const Mat4 persp = cam.projection_matrix(16.0f / 9.0f);

    cam.set_projection_mode(ProjectionMode::Orthographic);
    cam.set_ortho_size(3.0f);
    const Mat4 ortho = cam.projection_matrix(16.0f / 9.0f);

    EXPECT_NE(persp[3][3], ortho[3][3]); // perspective w!=1, ortho w==1
    EXPECT_FLOAT_EQ(ortho[3][3], 1.0f);

    cam.set_view_preset(CameraViewPreset::Front, Vec3{0.0f, 0.5f, 0.0f}, 4.0f);
    EXPECT_NEAR(cam.distance(), 4.0f, 1e-3f);

    cam.set_view_preset(CameraViewPreset::Top, Vec3{0.0f, 0.0f, 0.0f}, 5.0f);
    EXPECT_GT(cam.position().y, 1.0f);

    cam.set_view_preset(CameraViewPreset::Isometric, Vec3{0.0f}, 6.0f);
    EXPECT_NEAR(cam.distance(), 6.0f, 1e-2f);

    cam.fit_to_bounds(Vec3{-2.0f, 0.0f, -1.0f}, Vec3{2.0f, 2.0f, 1.0f});
    EXPECT_NEAR(cam.target().x, 0.0f, 1e-4f);
    EXPECT_NEAR(cam.target().y, 1.0f, 1e-4f);
    EXPECT_NEAR(cam.target().z, 0.0f, 1e-4f);
    EXPECT_GT(cam.distance(), 0.0f);
}

TEST(RenderingTest, SurfaceReconstructorProducesClosedMeshWithUnitNormals) {
    ParticleSystem particles(128);
    particles.spawn_block(Vec3{-0.25f, -0.25f, -0.25f}, Vec3{0.25f, 0.25f, 0.25f}, 0.12f, Vec3{0.0f}, 0.02f);
    ASSERT_GT(particles.count(), 0u);

    SurfaceReconstructionParams params{};
    params.domain_min = Vec3{-0.8f, -0.8f, -0.8f};
    params.domain_max = Vec3{ 0.8f,  0.8f,  0.8f};
    params.nx = 16;
    params.ny = 16;
    params.nz = 16;
    params.kernel_radius = 0.28f;
    params.iso_level = 0.30f;
    params.smoothing_iterations = 2;

    SurfaceReconstructor recon;
    const ReconstructedSurface surf = recon.reconstruct(particles.particles(), params);

    ASSERT_FALSE(surf.empty());
    EXPECT_GT(surf.triangle_count(), 0u);
    EXPECT_EQ(surf.indices.size() % 3, 0u);

    for (u32 idx : surf.indices) {
        EXPECT_LT(idx, static_cast<u32>(surf.vertices.size()));
    }
    for (const auto& v : surf.vertices) {
        const f32 nlen = glm::length(v.normal);
        EXPECT_NEAR(nlen, 1.0f, 1e-2f);
    }
}
