# 3D Marching Tetrahedra Surface Reconstruction

This document describes AQUA's continuous 3D fluid surface reconstruction module (`src/rendering/surface/surface_reconstructor.{hpp,cpp}`) and its companion PBR shader (`shaders/rendering/mesh_pbr.{vert,frag}`).

## Root Cause Identified in `src/main.cpp`

Prior to this module, `src/main.cpp` initialized the Vulkan context and swapchain but ran an empty `glfwPollEvents()` loop with no draw calls, vertex/index buffer uploads, or render pass recording. As a result, no continuous 3D fluid geometry was emitted to the swapchain.

## Density Field & 6-Tetrahedra Kuhn Decomposition

`SurfaceReconstructor::reconstruct` converts SPH particle positions into a closed, indexed 3D triangle mesh (`ReconstructedSurface`) without modifying the underlying physics state:

1. **Scalar Density Field**: Samples an isotropic Wyvill/Poly6 kernel on a regular `nx x ny x nz` grid spanning `[domain_min, domain_max]` with configurable `kernel_radius` and `iso_level`.
2. **Marching Tetrahedra (6-tet Kuhn Decomposition)**: Splits each grid cube into 6 tetrahedra sharing the main diagonal. For each tetrahedron, vertex scalar values are compared against `iso_level`, producing 0, 1, or 2 triangles per tetrahedron with consistent winding and no ambiguous saddle cases.

## Normals & Laplacian Smoothing

- **Analytical Gradient Normals**: Initial surface normals are computed via central differences on the density field (`-grad rho / |grad rho|`), pointing outward from the fluid volume.
- **Laplacian Smoothing**: `SurfaceReconstructor::laplacian_smooth` applies iterative Laplacian vertex smoothing (`lambda = 0.35f` by default) to remove grid stair-stepping, followed by recomputing smooth area-weighted vertex normals.

## PBR Water Shading (`shaders/rendering/mesh_pbr.{vert,frag}`)

The reconstructed `Vertex { pos, normal, uv, color }` mesh is shaded using:
- **Schlick Fresnel** (`F0 = 0.02` for water, `IOR = 1.333`) blending reflection and refraction.
- **Sky / Horizon Reflection** driven by the active lighting preset.
- **Beer-Lambert Depth Tint** for physically grounded shallow-to-deep color attenuation.
- **GGX Specular** highlights from the directional key light.
- **ACES Filmic Tone Mapping** with neutral exposure in Scientific mode.

## Remaining Integration Step

To display the reconstructed mesh live in the Vulkan window, wire the following into `src/main.cpp`:
1. Create a Vulkan render pass with color + depth attachments matching the swapchain.
2. Upload the `ReconstructedSurface` (and procedural environment meshes) into device-local vertex/index buffers.
3. Bind `mesh_pbr.{vert,frag}` pipeline, record draw calls each frame, and submit/present via `VkSwapchain`.
