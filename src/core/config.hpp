#pragma once

#include "core/types.hpp"
#include <string>

namespace aqua {

enum class SolverType {
    SPH,
    PBF,
    FLIP,
    MLS_MPM
};

struct SimConfig {
    SolverType solver{SolverType::SPH};
    u32 max_particles{65536};
    f32 smoothing_radius{0.045f};
    f32 rest_density{1000.0f};
    f32 stiffness{50.0f};
    f32 viscosity{0.02f};
    f32 surface_tension{0.05f};
    f32 fixed_dt{1.0f / 120.0f};
    u32 substeps{2};
    Vec3 gravity{0.0f, -9.81f, 0.0f};
    AABB bounds{Vec3{-1.0f, 0.0f, -1.0f}, Vec3{1.0f, 2.0f, 1.0f}};
};

struct WindowConfig {
    std::string title{"Aqua - Vulkan Fluid Simulation"};
    u32 width{1280};
    u32 height{720};
    bool vsync{true};
    bool resizable{true};
};

struct AppConfig {
    WindowConfig window{};
    SimConfig sim{};
};

} // namespace aqua
