# AQUA — Vulkan Real-Time Fluid Simulation

![AQUA Hero Banner](docs/media/aqua_hero.png)

A modular C++20 and Vulkan real-time fluid simulation framework featuring SPH/DFSPH physics, 15 GLSL-to-SPIR-V compute/rendering/post-process shaders, a screen-space water surface reconstruction pipeline, and 7 cinematic scene presets.

---

## Live Simulation Preview

![Dam Break SPH Simulation](docs/media/dam_break.gif)

*Rendered from AQUA's `SphSolver::step_cpu` dam-break reference solver (384 particles, 30 frames).*

---

## 7 Cinematic Scenes

![7 Cinematic Scenes Overview](docs/media/scenes_overview.png)

| # | Scene | Description |
|---|-------|-------------|
| 1 | **Ocean Lab** | Wide open-water tank for wave propagation and buoyancy experiments |
| 2 | **Waterfall** | Elevated emitter pouring into a deep basin with splash and foam zones |
| 3 | **Glass Lab** | Controlled refractive enclosure highlighting Beer–Lambert absorption and caustics |
| 4 | **Dam Break** | Classic collapsing water column for validating SPH pressure and wave run-up |
| 5 | **Infinite Studio** | Minimalist studio lighting backdrop for material and optical parameter tuning |
| 6 | **Wave Chamber** | Narrow flume designed for standing waves, reflection, and rigid-body drag |
| 7 | **Cosmic Water Gallery** | High-contrast dark environment showcasing specular highlights and HDR bloom |

---

## Architecture & Tech Stack

- **Language & Build:** C++20, CMake 4.5.2, Ninja
- **Graphics & Compute:** Vulkan (`1.4.312` runtime), GLFW3, GLM, `glslc` → SPIR-V
- **Shaders (15 total):**
  - **4 Compute** (`shaders/compute/`): `spatial_hash.comp`, `density_pressure.comp`, `forces.comp`, `integrate.comp`
  - **8 Rendering** (`shaders/rendering/`): `particle_depth.{vert,frag}`, `particle_thickness.{vert,frag}`, `water_surface.{vert,frag}`, `debug_particles.{vert,frag}`
  - **3 Post-Process** (`shaders/postprocess/`): `bilateral_filter.frag`, `bloom_extract.frag`, `tonemap.frag`
- **Physics Engine (`src/physics/`):**
  - Particle system with quality presets (`Low`, `Medium`, `High`, `Ultra`, `Experimental`)
  - SPH/DFSPH solver interface with CPU reference stepper and adaptive CFL timestep
  - Domain & primitive SDF collisions (`Wood`, `Metal`, `Plastic`, `Rubber`, `Stone`) with buoyancy and drag
- **Rendering Pipeline (`src/rendering/`):**
  - Modular 8-pass render graph (shadow/environment, depth, thickness, bilateral smooth, composite, bloom, tone map)
  - Physically based water material parameters (IOR, RGB absorption, Fresnel F0, roughness, caustics, foam, underwater fog)
  - Cinematic post-processing (ACES filmic tone mapping, bloom, vignette, chromatic aberration)
- **Scene, Camera, Input & UI (`src/scenes/`, `src/camera/`, `src/input/`, `src/ui/`):**
  - Orbit / free-fly / cinematic camera with smooth transitions and impact shake
  - GLFW input manager with drag/throw/wave/vortex/push interaction modes
  - Pure C++20 UI theme and HUD state definitions

See [docs/architecture.md](docs/architecture.md) for the full technical architecture breakdown.

---

## Verified Hardware & Runtime Output

Tested on **NVIDIA Quadro M2000M** (Discrete GPU, Vulkan API `1.4.312`, driver `580.178.04`):

```text
[INFO] [Aqua] Starting Aqua - Vulkan Fluid Simulation
[WARN] [VkContext] Validation layer requested but not available.
[INFO] [VkContext] Selected GPU: Quadro M2000M
[INFO] [VkContext] Vulkan context initialized successfully.
[INFO] [Aqua] Initialized swapchain (1902x2069, 3 images).
```

- **Unit Tests:** `8/8` GoogleTest cases passing via CTest (`MassConservation`, `GravityAcceleration`, `DensityAndPressureComputation`, `DomainAndSdfCollisionResponse`, `BuoyancyWoodFloatsStoneAndMetalSink`, `AdaptiveCflTimestep`, `QualityPresets`, `AllSevenScenesValid`).

---

## Build, Run & Test

```bash
# Configure and build (Debug, compiles all 15 GLSL shaders to SPIR-V)
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build

# Run the application
./build/aqua

# Run unit tests
ctest --test-dir build --output-on-failure
```

---

## Known Limitations

- Vulkan validation layers (`VK_LAYER_KHRONOS_validation`) are not installed in the test environment (logged as a warning at startup).
- VMA and Dear ImGui are not bundled locally; `VkBufferWrapper`/`VkImageWrapper` use direct Vulkan memory allocation and the UI layer currently defines pure C++20 theme/HUD state.
- `main.cpp` currently bootstraps the window, Vulkan context, and swapchain; wiring the full live compute-to-render frame loop is the next integration milestone.
