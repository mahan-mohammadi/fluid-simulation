#include "scenes/scene_manager.hpp"

namespace aqua {

SceneManager::SceneManager() {
    init_scenes();
}

const SceneDefinition& SceneManager::current_scene() const {
    return m_scenes.at(m_current_index);
}

bool SceneManager::select_scene(usize index) {
    if (index >= m_scenes.size()) {
        return false;
    }
    m_current_index = index;
    return true;
}

bool SceneManager::select_scene_by_id(u32 id) {
    for (usize i = 0; i < m_scenes.size(); ++i) {
        if (m_scenes[i].id == id) {
            m_current_index = i;
            return true;
        }
    }
    return false;
}

void SceneManager::next_scene() {
    if (!m_scenes.empty()) {
        m_current_index = (m_current_index + 1) % m_scenes.size();
    }
}

void SceneManager::prev_scene() {
    if (!m_scenes.empty()) {
        m_current_index = (m_current_index + m_scenes.size() - 1) % m_scenes.size();
    }
}

void SceneManager::init_scenes() {
    m_scenes.clear();
    m_scenes.reserve(8);

    // 1. Hydrostatic Equilibrium
    {
        SceneDefinition s{};
        s.id = 1;
        s.code = "01";
        s.name = "Hydrostatic Equilibrium";
        s.scientific_objective = "Verify linear hydrostatic pressure gradient p(y) = rho * g * (h0 - y) and zero spurious velocity.";
        s.initial_conditions = "Quiescent fluid column of height 1.0 m at T = 293.15 K, v = 0 m/s.";
        s.description = "Baseline validation case for WCSPH/DFSPH pressure solver stability and mass conservation.";
        s.sim.solver = SolverType::SPH;
        s.sim.max_particles = 32768;
        s.sim.rest_density = 998.2f;
        s.sim.viscosity = 0.01f;
        s.sim.bounds = AABB{Vec3{-0.5f, 0.0f, -0.5f}, Vec3{0.5f, 1.5f, 0.5f}};
        s.boundary_conditions = {
            {"TankFloor", "NoSlip", Vec3{0.0f}},
            {"SideWalls", "FreeSlip", Vec3{0.0f}},
        };
        s.probes = {
            {"P_bottom", Vec3{0.0f, 0.1f, 0.0f}, "pressure"},
            {"P_mid", Vec3{0.0f, 0.5f, 0.0f}, "pressure"},
            {"P_surface", Vec3{0.0f, 0.9f, 0.0f}, "pressure"},
        };
        s.camera_presets = {{"Elevation", Vec3{0.0f, 0.8f, 2.8f}, Vec3{0.0f, 0.5f, 0.0f}, 40.0f, {}}};
        m_scenes.push_back(std::move(s));
    }

    // 2. Dam-Break Experiment
    {
        SceneDefinition s{};
        s.id = 2;
        s.code = "02";
        s.name = "Dam-Break Experiment";
        s.scientific_objective = "Benchmark unsteady free-surface wave front propagation and wall impact pressure against Martin & Moyce data.";
        s.initial_conditions = "Rectangular water column (1.0 x 1.2 x 1.0 m) released instantaneously at t = 0 s.";
        s.description = "Classic transient CFD benchmark for free-surface tracking, impact peaks, and energy dissipation.";
        s.sim.solver = SolverType::SPH;
        s.sim.max_particles = 65536;
        s.sim.bounds = AABB{Vec3{-2.0f, 0.0f, -0.6f}, Vec3{2.0f, 2.0f, 0.6f}};
        s.boundary_conditions = {
            {"Floor", "NoSlip", Vec3{0.0f}},
            {"RightWall", "Solid", Vec3{0.0f}},
        };
        s.probes = {
            {"ImpactSensor", Vec3{1.95f, 0.2f, 0.0f}, "pressure"},
            {"MidChannel", Vec3{0.0f, 0.15f, 0.0f}, "velocity"},
        };
        s.camera_presets = {{"SideOrthographic", Vec3{0.0f, 1.1f, 4.8f}, Vec3{0.0f, 0.6f, 0.0f}, 38.0f, {}}};
        m_scenes.push_back(std::move(s));
    }

    // 3. Poiseuille Flow
    {
        SceneDefinition s{};
        s.id = 3;
        s.code = "03";
        s.name = "Poiseuille Flow";
        s.scientific_objective = "Validate parabolic laminar velocity profile u(y) = (-dp/dx)/(2*mu) * y * (H - y) between parallel plates.";
        s.initial_conditions = "Pressure-driven incompressible flow in a channel of height H = 0.5 m, Re < 50.";
        s.description = "Analytical validation of viscous shear diffusion and no-slip boundary enforcement.";
        s.sim.solver = SolverType::SPH;
        s.sim.max_particles = 32768;
        s.sim.gravity = Vec3{0.0f, 0.0f, 0.0f};
        s.sim.viscosity = 0.05f;
        s.sim.bounds = AABB{Vec3{-1.5f, 0.0f, -0.25f}, Vec3{1.5f, 0.5f, 0.25f}};
        s.boundary_conditions = {
            {"TopPlate", "NoSlip", Vec3{0.0f}},
            {"BottomPlate", "NoSlip", Vec3{0.0f}},
            {"Inlet", "Inlet", Vec3{1.0f, 0.0f, 0.0f}},
            {"Outlet", "Outlet", Vec3{0.0f}},
        };
        s.probes = {
            {"CenterLine", Vec3{0.0f, 0.25f, 0.0f}, "velocity"},
            {"QuarterLine", Vec3{0.0f, 0.125f, 0.0f}, "velocity"},
        };
        s.camera_presets = {{"ChannelProfile", Vec3{0.0f, 0.25f, 2.2f}, Vec3{0.0f, 0.25f, 0.0f}, 36.0f, {}}};
        m_scenes.push_back(std::move(s));
    }

    // 4. Couette Flow
    {
        SceneDefinition s{};
        s.id = 4;
        s.code = "04";
        s.name = "Couette Flow";
        s.scientific_objective = "Verify linear steady-state shear velocity profile u(y) = U_top * (y / H) between a stationary and moving plate.";
        s.initial_conditions = "Quiescent viscous fluid between plates separated by H = 0.5 m; top plate moves at U_top = 1.0 m/s.";
        s.description = "Direct test of moving wall boundary conditions and steady viscous momentum transport.";
        s.sim.solver = SolverType::SPH;
        s.sim.max_particles = 32768;
        s.sim.gravity = Vec3{0.0f, 0.0f, 0.0f};
        s.sim.viscosity = 0.05f;
        s.sim.bounds = AABB{Vec3{-1.5f, 0.0f, -0.25f}, Vec3{1.5f, 0.5f, 0.25f}};
        s.boundary_conditions = {
            {"BottomPlate", "NoSlip", Vec3{0.0f}},
            {"TopPlate", "Moving", Vec3{1.0f, 0.0f, 0.0f}},
        };
        s.probes = {
            {"MidShear", Vec3{0.0f, 0.25f, 0.0f}, "velocity"},
        };
        s.camera_presets = {{"ShearView", Vec3{0.0f, 0.25f, 2.2f}, Vec3{0.0f, 0.25f, 0.0f}, 36.0f, {}}};
        m_scenes.push_back(std::move(s));
    }

    // 5. Water Impact
    {
        SceneDefinition s{};
        s.id = 5;
        s.code = "05";
        s.name = "Water Impact";
        s.scientific_objective = "Quantify rigid-body slamming force, splash jet velocity, and peak impact pressure on water entry.";
        s.initial_conditions = "Solid sphere (rho = 1800 kg/m^3, r = 0.2 m) released from y = 1.4 m onto a quiescent 0.6 m pool.";
        s.description = "Two-way fluid-structure interaction (FSI) benchmark for buoyancy, drag, and impulse transfer.";
        s.sim.solver = SolverType::PBF;
        s.sim.max_particles = 65536;
        s.sim.bounds = AABB{Vec3{-1.5f, 0.0f, -1.5f}, Vec3{1.5f, 2.0f, 1.5f}};
        s.rigid_bodies.push_back({"ImpactorSphere", Vec3{0.0f, 1.4f, 0.0f}, 0.2f, 1800.0f});
        s.probes = {{"SubmergedPressure", Vec3{0.0f, 0.25f, 0.0f}, "pressure"}};
        s.camera_presets = {{"ImpactFrame", Vec3{2.4f, 1.2f, 2.8f}, Vec3{0.0f, 0.6f, 0.0f}, 42.0f, {}}};
        m_scenes.push_back(std::move(s));
    }

    // 6. Sloshing Tank
    {
        SceneDefinition s{};
        s.id = 6;
        s.code = "06";
        s.name = "Sloshing Tank";
        s.scientific_objective = "Measure free-surface elevation amplitude and wall pressure under harmonic lateral excitation.";
        s.initial_conditions = "Partially filled rectangular tank (fill ratio 0.5) subjected to sinusoidal lateral acceleration.";
        s.description = "Validation of dynamic tank excitation and damping of standing surface waves.";
        s.sim.solver = SolverType::PBF;
        s.sim.max_particles = 65536;
        s.sim.bounds = AABB{Vec3{-1.8f, 0.0f, -0.6f}, Vec3{1.8f, 1.4f, 0.6f}};
        s.boundary_conditions = {{"TankWalls", "Moving", Vec3{0.0f}}};
        s.probes = {
            {"LeftWaveGauge", Vec3{-1.5f, 0.5f, 0.0f}, "elevation"},
            {"RightWaveGauge", Vec3{1.5f, 0.5f, 0.0f}, "elevation"},
        };
        s.camera_presets = {{"TankElevation", Vec3{0.0f, 1.0f, 4.2f}, Vec3{0.0f, 0.5f, 0.0f}, 40.0f, {}}};
        m_scenes.push_back(std::move(s));
    }

    // 7. Free-Surface Flow
    {
        SceneDefinition s{};
        s.id = 7;
        s.code = "07";
        s.name = "Free-Surface Flow";
        s.scientific_objective = "Characterize open-channel flow over a submerged rectangular weir and downstream hydraulic jump.";
        s.initial_conditions = "Steady inlet discharge over a fixed weir obstacle with open outflow boundary.";
        s.description = "Open-channel hydraulics test for Froude number transition and energy dissipation.";
        s.sim.solver = SolverType::FLIP;
        s.sim.max_particles = 98304;
        s.sim.bounds = AABB{Vec3{-2.5f, 0.0f, -0.8f}, Vec3{2.5f, 1.8f, 0.8f}};
        s.obstacles.push_back({"SubmergedWeir", Vec3{0.0f, 0.35f, 0.0f}, Vec3{0.3f, 0.7f, 1.6f}, Vec3{0.38f, 0.42f, 0.48f}, false});
        s.emitters.push_back({"ChannelInlet", Vec3{-2.3f, 0.7f, 0.0f}, Vec3{1.0f, 0.0f, 0.0f}, 1.8f, 0.25f, 5000.0f, true});
        s.probes = {
            {"UpstreamHead", Vec3{-1.2f, 0.6f, 0.0f}, "elevation"},
            {"DownstreamJump", Vec3{1.2f, 0.4f, 0.0f}, "velocity"},
        };
        s.camera_presets = {{"WeirOverview", Vec3{0.0f, 1.4f, 5.2f}, Vec3{0.0f, 0.5f, 0.0f}, 42.0f, {}}};
        m_scenes.push_back(std::move(s));
    }

    // 8. Droplet Dynamics
    {
        SceneDefinition s{};
        s.id = 8;
        s.code = "08";
        s.name = "Droplet Dynamics";
        s.scientific_objective = "Verify surface-tension-driven equilibrium spherical shape and oscillation frequency of a droplet.";
        s.initial_conditions = "Zero-gravity ellispoidal fluid droplet with sigma = 0.0728 N/m at rest.";
        s.description = "Micro-scale interfacial tension benchmark checking Young-Laplace pressure jump.";
        s.sim.solver = SolverType::SPH;
        s.sim.max_particles = 32768;
        s.sim.gravity = Vec3{0.0f, 0.0f, 0.0f};
        s.sim.surface_tension = 0.0728f;
        s.sim.bounds = AABB{Vec3{-0.8f, -0.8f, -0.8f}, Vec3{0.8f, 0.8f, 0.8f}};
        s.probes = {{"DropletCore", Vec3{0.0f, 0.0f, 0.0f}, "pressure"}};
        s.camera_presets = {{"MacroCenter", Vec3{0.0f, 0.0f, 1.9f}, Vec3{0.0f, 0.0f, 0.0f}, 36.0f, {}}};
        m_scenes.push_back(std::move(s));
    }
}

} // namespace aqua
