# AQUA — Scientific CFD & 3D SPH Fluid Simulation Workstation

![AQUA 3D Scientific CFD Workstation](docs/media/aqua_hero.png)

A C++20 and Vulkan **scientific CFD workstation** featuring a procedural 3D concrete dam-break flume, continuous Fresnel/Beer–Lambert shaded water surface reconstruction, 5 calibrated lighting presets, 12 scientific visualization modes, ParaView/ANSYS-style colormaps (`Viridis`, `Inferno`, `Plasma`, `Coolwarm`), SI-unit parameter control, measurement probes, CSV export, and analytical validation.

---

## Live Simulation Preview

![Dam-Break Continuous Water Surface Simulation](docs/media/dam_break.gif)

*16-frame Vulkan PBR render (`Quadro M2000M`) of the reconstructed 3D Marching Tetrahedra water surface (`72×34×32` grid, up to `93,148` triangles/frame) driven by `SphSolver::step_cpu` inside the concrete flume.*

![AQUA 3D Dam-Break Multi-Timestamp Sequence](docs/media/dam_break_sequence.png)

*Multi-timestamp verification (`t = 0.00 s` initial rectangular reservoir → `t = 0.24 s` collapse & moving front → `t = 0.48 s` channel surge → `t = 0.72 s` far-wall impact & settling).*

---

## 8 Reproducible Scientific Experiments

![8 Scientific CFD Experiments Overview](docs/media/scenes_overview.png)

| # | Experiment | Environment | Focus |
|---|------------|-------------|-------|
| 1 | **Hydrostatic Equilibrium** | Glass Tank | Static pressure distribution ($P = \rho g h$) verification against analytical profile |
| 2 | **Dam-Break Experiment** | Concrete Flume | Transient free-surface collapse, wave front celerity, and wall impact |
| 3 | **Poiseuille Flow** | Channel | Pressure-driven channel flow validated against parabolic analytical velocity profile |
| 4 | **Couette Flow** | Channel | Shear-driven laminar flow between moving and stationary parallel plates |
| 5 | **Water Impact** | Concrete Flume | High-gradient impact dynamics, pressure spikes, and solid-fluid interaction |
| 6 | **Sloshing Tank** | Glass Tank | Harmonic tank excitation, free-surface oscillation, and momentum conservation |
| 7 | **Free-Surface Flow** | Channel | Open-channel flow with inlet/outlet boundaries and surface normal reconstruction |
| 8 | **Droplet Dynamics** | Glass Tank | Surface tension, cohesion, and kinetic energy evolution in isolated droplets |

---

## 3D Graphics & Scientific Capabilities

- **Procedural 3D Environments (`src/rendering/environment/procedural_geometry.{hpp,cpp}`):**
  - **Concrete Dam-Break Flume:** Floor, side/back walls, structural ribs, brushed-steel removable gate, and measurement ruler strip
  - **Transparent Glass Tank:** Hydrostatic, sloshing, and droplet experiment enclosure
  - **Channel with Obstacles:** Poiseuille and free-surface flow test channel
  - **PBR Material Presets:** `Concrete`, `BrushedSteel`, `LaboratoryGlass`, `MeasurementPlate`
- **Lighting Presets (`src/rendering/lighting/lighting_presets.hpp`):**
  - `Laboratory`, `NeutralScientific`, `OutdoorDaylight`, `Studio`, `DramaticLowKey`
- **3D Surface Reconstruction (`src/rendering/surface/surface_reconstructor.{hpp,cpp}`):**
  - 6-tetrahedra Kuhn decomposition (**Marching Tetrahedra**) over a 3D Wyvill/Poly6 scalar density field
  - Central-difference analytical gradient normals (`-grad ρ / |grad ρ|`) with Laplacian smoothing
  - PBR fluid mesh shaders (`shaders/rendering/mesh_pbr.{vert,frag}`) with Schlick Fresnel, sky/horizon reflection, Beer–Lambert depth tint, GGX specular, and ACES filmic tone mapping
  - See [docs/surface_reconstruction.md](docs/surface_reconstruction.md) for full details and remaining integration notes
- **Water Surface & Scientific Visualization (`src/rendering/`, `shaders/`):**
  - Continuous screen-space surface reconstruction (`shaders/rendering/water_surface.frag`) with Fresnel, reflection, refraction, Beer–Lambert absorption, specular highlights, and restrained foam
  - Direct **scalar colormap overlay** (`Viridis`, `Inferno`, `Plasma`, `Coolwarm`) on the reconstructed water surface
  - **12 Visualization Modes:** `FluidSurface` (default), `Particles`, `VelocityMagnitude`, `VelocityVectors`, `Pressure`, `Density`, `Vorticity`, `KineticEnergy`, `Temperature`, `SurfaceNormals`, `FluidBoundaries`, `CollisionGeometry`
  - **Clipping Plane** and `RenderMode::Scientific` neutral tone mapping (bloom/vignette/chromatic aberration disabled)
- **Camera & Viewport Toolbar (`src/camera/`, `src/ui/`):**
  - `Perspective` / `Orthographic` projection modes, `Front` / `Side` / `Top` / `Isometric` view presets, and `fit_to_bounds()`
  - `ViewportToolbarState` with render mode, lighting preset, projection toggle, grid/axes/ruler/surface/particles visibility, orientation gizmo, and scale bar
- **Measurement, Validation & Export (`src/physics/analysis/`):**
  - `PointProbe` & `LineProbe` field sampling, `TimeSeriesSample` recording, SI-unit CSV export
  - Analytical validators: `analytical_hydrostatic_pressure`, `analytical_poiseuille_velocity`, `analytical_couette_velocity`, `compute_l2_error`

See [docs/architecture.md](docs/architecture.md) for the full technical architecture breakdown.

---

## Verified Hardware, Shaders & Tests

- **GPU:** NVIDIA Quadro M2000M (Discrete GPU, Vulkan API `1.4.312`, driver `580.178.04`)
- **Shaders:** **17/17** GLSL shaders compiled to SPIR-V via `glslc` (4 compute, 10 rendering, 3 post-process)
- **Runtime:**
  ```text
  [INFO] [Aqua] Starting Aqua - Vulkan Fluid Simulation
  [WARN] [VkContext] Validation layer requested but not available.
  [INFO] [VkContext] Selected GPU: Quadro M2000M
  [INFO] [VkContext] Vulkan context initialized successfully.
  [INFO] [Aqua] Initialized swapchain (1902x2069, 3 images).
  ```
- **Unit Tests:** **14/14 passed (100%, 0.09s)** via CTest, including `SurfaceReconstructorProducesClosedMeshWithUnitNormals`, `LightingPresetsValid`, `ProceduralEnvironmentsValid`, and `ProjectionModesViewPresetsAndFitToBounds`.

---

## Build, Run & Test

```bash
# Configure and build (Debug, compiles all 17 GLSL shaders to SPIR-V)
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
