# AQUA — Scientific CFD & SPH Fluid Simulation Workstation

![AQUA Scientific CFD Workstation](docs/media/aqua_hero.png)

A C++20 and Vulkan **scientific CFD workstation** for real-time and validated Smoothed Particle Hydrodynamics (SPH/DFSPH) simulation, featuring a restrained dark-graphite interface (`#1A1D21` / `#22262B`), 12 scientific visualization modes, ParaView/ANSYS-style colormaps (`Viridis`, `Inferno`, `Plasma`, `Coolwarm`), SI-unit parameter control, clipping planes, measurement probes, CSV export, and analytical validation.

---

## Live Simulation Preview

![Dam-Break SPH Simulation (Viridis)](docs/media/dam_break.gif)

*Real `SphSolver::step_cpu` dam-break export (384 particles, 30 frames) colored by velocity magnitude using the **Viridis** colormap with labeled colorbar and timestamp.*

---

## 8 Reproducible Scientific Experiments

![8 Scientific CFD Experiments Overview](docs/media/scenes_overview.png)

| # | Experiment | Focus |
|---|------------|-------|
| 1 | **Hydrostatic Equilibrium** | Static pressure distribution ($P = \rho g h$) verification against analytical profile |
| 2 | **Dam-Break Experiment** | Transient free-surface collapse, wave front celerity, and wall impact |
| 3 | **Poiseuille Flow** | Pressure-driven channel flow validated against parabolic analytical velocity profile |
| 4 | **Couette Flow** | Shear-driven laminar flow between moving and stationary parallel plates |
| 5 | **Water Impact** | High-gradient impact dynamics, pressure spikes, and solid-fluid interaction |
| 6 | **Sloshing Tank** | Harmonic tank excitation, free-surface oscillation, and momentum conservation |
| 7 | **Free-Surface Flow** | Open-channel flow with inlet/outlet boundaries and surface normal reconstruction |
| 8 | **Droplet Dynamics** | Surface tension, cohesion, and kinetic energy evolution in isolated droplets |

---

## Key Scientific Capabilities

- **Visualization & Post-Processing (`src/rendering/`, `shaders/`):**
  - **12 Visualization Modes:** `FluidSurface`, `Particles`, `VelocityMagnitude`, `VelocityVectors`, `Pressure`, `Density`, `Vorticity`, `KineticEnergy`, `Temperature`, `SurfaceNormals`, `FluidBoundaries`, `CollisionGeometry`
  - **4 Scientific Colormaps:** `Viridis`, `Inferno`, `Plasma`, `Coolwarm` (C++20 evaluator in `src/rendering/scientific/colormaps.hpp` + GLSL implementation in `shaders/rendering/debug_particles.frag`)
  - **Clipping Plane:** Configurable axis and offset for cross-sectional inspection
  - **`RenderMode::Scientific`:** Neutral linear-to-sRGB / restrained ACES tone mapping with bloom, vignette, and chromatic aberration disabled
- **Measurement, Validation & Export (`src/physics/analysis/`):**
  - **Point & Line Probes:** Sample velocity, pressure, density, vorticity, and kinetic energy at arbitrary coordinates
  - **Time-Series Recording:** Mean/max velocity, mean pressure/density, total kinetic energy, total mass, mass conservation error (%), momentum, pressure residual
  - **CSV Export:** Clean SI-unit CSV output for time-series and probe profiles
  - **Analytical Validators:** `analytical_hydrostatic_pressure`, `analytical_poiseuille_velocity`, `analytical_couette_velocity`, `compute_l2_error`
- **Workstation UI State (`src/ui/`):**
  - Restrained dark-graphite palette (`#1A1D21` base, `#22262B` panels, `#2D333B` borders, muted `#3B82F6` / `#94A3B8` accents)
  - Multi-panel layout structs: Left Hierarchy, Center Viewport, Right SI Inspector, Bottom Timeline/Plots/Logs
  - Boundary conditions (`NoSlip`, `FreeSlip`, `Inlet`, `Outlet`, `Solid`, `Moving`) and checkpoint/export controls

See [docs/architecture.md](docs/architecture.md) for the full technical architecture breakdown.

---

## Verified Hardware, Shaders & Tests

- **GPU:** NVIDIA Quadro M2000M (Discrete GPU, Vulkan API `1.4.312`, driver `580.178.04`)
- **Shaders:** **15/15** GLSL shaders compiled to SPIR-V via `glslc` (4 compute, 8 rendering, 3 post-process)
- **Runtime:**
  ```text
  [INFO] [Aqua] Starting Aqua - Vulkan Fluid Simulation
  [WARN] [VkContext] Validation layer requested but not available.
  [INFO] [VkContext] Selected GPU: Quadro M2000M
  [INFO] [VkContext] Vulkan context initialized successfully.
  [INFO] [Aqua] Initialized swapchain (1902x2069, 3 images).
  ```
- **Unit Tests:** **10/10 passed (100%, 0.07s)** via CTest, including `AllEightScientificExperimentsValid`, `ColormapsRangeAndEndpoints`, and `ProbesTimeSeriesCsvAndAnalyticalValidators`.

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
- VMA and Dear ImGui are not bundled locally; `VkBufferWrapper`/`VkImageWrapper` use direct Vulkan memory allocation and the UI layer currently defines pure C++20 workstation theme/HUD state.
- `main.cpp` currently bootstraps the window, Vulkan context, and swapchain; wiring the live compute-to-render frame loop and interactive GUI host is the next integration milestone.
