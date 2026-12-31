#pragma once

#include "core/types.hpp"
#include "physics/particles/particle_system.hpp"
#include "rendering/environment/procedural_geometry.hpp"
#include <glm/glm.hpp>
#include <vector>

namespace aqua {

struct SurfaceReconstructionParams {
    glm::vec3 domain_min{-2.0f, -1.0f, -1.0f};
    glm::vec3 domain_max{ 2.0f,  1.5f,  1.0f};
    i32 nx{36};
    i32 ny{24};
    i32 nz{20};
    f32 kernel_radius{0.28f};
    f32 iso_level{0.35f};
    i32 smoothing_iterations{2};
};

struct ReconstructedSurface {
    std::vector<rendering::Vertex> vertices;
    std::vector<u32> indices;
    f32 min_field{0.0f};
    f32 max_field{0.0f};
    u32 active_cells{0};

    [[nodiscard]] bool empty() const noexcept { return indices.empty(); }
    [[nodiscard]] u32 triangle_count() const noexcept { return static_cast<u32>(indices.size() / 3); }
};

/// Reconstructs a continuous, closed, 3D indexed triangle mesh from SPH particle
/// positions using a 3D isotropic density field and Marching Tetrahedra (6-tet
/// cube decomposition). Computes smooth analytical gradient normals and optional
/// Laplacian vertex smoothing without altering the underlying physics state.
class SurfaceReconstructor {
public:
    SurfaceReconstructor() = default;

    [[nodiscard]] ReconstructedSurface reconstruct(
        const std::vector<SimParticle>& particles,
        const SurfaceReconstructionParams& params) const;

    /// Smooths vertex positions and recomputes smooth area-weighted normals.
    static void laplacian_smooth(ReconstructedSurface& surface, i32 iterations, f32 lambda = 0.35f);
};

} // namespace aqua
