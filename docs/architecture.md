# AQUA Architecture

AQUA is a C++20 / Vulkan fluid simulation and cinematic rendering sandbox.

## Directory Layout

- `src/core/`: shared math/types, simulation config, logging, and profiling helpers.
- `src/vulkan/`: zero-dependency Vulkan wrappers (`VkContext`, `VkBufferWrapper`, `VkImageWrapper`, `VkShader`, `VkSwapchain`, `VkPipelineWrapper`).
- `src/physics/`:
  - `particles/particle_system.{hpp,cpp}`: 64-byte `std430`-aligned `SimParticle`, emitters (`Point`, `Sphere`, `Box`, `Disk`), and 5 quality presets (`Low`, `Medium`, `High`, `Ultra`, `Experimental`).
  - `collisions/collision_system.{hpp,cpp}`: domain AABB, SDF colliders (`Plane`, `Sphere`, `Box`, `Cylinder`), rigid-body materials (`Wood`, `Metal`, `Plastic`, `Rubber`, `Stone`), buoyancy, hydrodynamic drag, and two-way fluid-solid coupling.
  - `solvers/sph_solver.{hpp,cpp}`: WCSPH/DFSPH solver with a CPU reference stepper and Vulkan compute orchestration.
- `src/rendering/`:
  - `passes/render_pass_graph.{hpp,cpp}`: 8-pass render graph (Shadow/Env, Fluid Depth, Fluid Thickness, Bilateral Smooth, Fluid Composite, Bloom Extract, Tone Map, Debug Particles).
  - `materials/water_material.{hpp,cpp}`: optical water parameters (IOR, Schlick F0, Beer-Lambert absorption, SSS, caustics, foam, underwater fog) and 5 presets.
  - `effects/cinematic_effects.{hpp,cpp}`: HDR bloom, ACES filmic tone mapping, underwater transition, DoF, camera shake, mist/spray/bubble parameters.
- `src/camera/`: camera controller and presets.
- `src/input/`: keyboard/mouse input state.
- `src/scenes/`: `SceneManager` defining the 7 cinematic scenes (`01`–`07`).
- `src/ui/`: pure C++ HUD state and theme tokens (`hud_state.{hpp,cpp}`, `ui_theme.hpp`).
- `shaders/compute/`: `spatial_hash.comp`, `density_pressure.comp`, `forces.comp`, `integrate.comp`.
- `shaders/rendering/`: `particle_depth.{vert,frag}`, `particle_thickness.{vert,frag}`, `water_surface.{vert,frag}`, `debug_particles.{vert,frag}`.
- `shaders/postprocess/`: `bilateral_filter.frag`, `bloom_extract.frag`, `tonemap.frag`.
- `tests/`: GTest suite (`test_physics.cpp`).

## SPH / DFSPH Simulation Architecture

1. **Spatial Hashing (`spatial_hash.comp`)**: maps active particle positions into uniform grid cells sized to the smoothing radius `h`.
2. **Density & Pressure (`density_pressure.comp`)**: computes neighbor density using the Poly6 kernel and pressure via Tait EOS (WCSPH) or divergence-free projection parameters (DFSPH).
3. **Forces (`forces.comp`)**: accumulates pressure gradient (Spiky kernel), viscosity Laplacian, surface tension, gravity, boundary/rigid-body forces, vorticity confinement, and foam generation.
4. **Integration (`integrate.comp`)**: advances velocities and positions with semi-implicit Euler using an adaptive CFL timestep, clamping against the domain bounds and updating foam/droplet state.
5. **CPU Reference Stepper**: `SphSolver::step_cpu` mirrors the core SPH loop on the CPU for headless verification and unit testing without a GPU.

## Vulkan Rendering Pipeline

The `RenderPassGraph` coordinates 8 modular passes:
1. Shadow / Environment
2. Fluid Depth (`particle_depth.{vert,frag}`) — sphere-impostor linear depth
3. Fluid Thickness (`particle_thickness.{vert,frag}`) — additive chord optical thickness
4. Bilateral Smooth (`bilateral_filter.frag`) — edge-preserving depth smoothing
5. Fluid Composite (`water_surface.{vert,frag}`) — reconstructed normals, Schlick Fresnel, sky reflection, refraction with Beer-Lambert absorption, specular, SSS, caustics, foam, and underwater fog
6. Bloom Extract (`bloom_extract.frag`) — soft-knee HDR bright-pass
7. Tone Map (`tonemap.frag`) — ACES filmic curve, exposure, color grading, underwater distortion/tint, chromatic aberration, vignette, gamma
8. Debug Particles (`debug_particles.{vert,frag}`) — velocity/density/pressure/normal heatmap

## 7 Cinematic Scenes

`SceneManager` defines 7 preset scenes (codes `"01"` through `"07"`), each with its own `SimConfig`, `LightingConfig`, emitters, obstacles, rigid bodies, and camera presets.

## Build & Test Instructions

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Requires CMake >= 3.20, Ninja, a C++20 compiler, Vulkan SDK (`glslc` or `glslangValidator`), GLFW3, GLM, and GTest (optional, for `aqua_tests`).

## Numerical Approximations & Known Limitations

- **CPU Reference Solver**: uses `O(N^2)` neighbor iteration and simplified Tait EOS for clarity and determinism in unit tests.
- **Buoyancy Model**: `CollisionSystem::step_rigid_bodies` treats dynamic rigid bodies as fully submerged when computing buoyant force (`rho_fluid * g * V`) and linear hydrodynamic drag.
- **Headless / No-GPU Environment**: `vulkaninfo` reports 0 Vulkan devices in this session, so GPU compute and rendering passes are compiled and validated via SPIR-V compilation rather than executed on hardware.
- **Zero-Dependency Vulkan & UI**: Vulkan Memory Allocator (VMA) and Dear ImGui are not installed locally, so `VkBufferWrapper`/`VkImageWrapper` use direct Vulkan memory allocation and `src/ui/` implements pure C++ UI state/theme structures in place of Dear ImGui.
