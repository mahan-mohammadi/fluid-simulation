#include "rendering/surface/surface_reconstructor.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <unordered_map>

namespace aqua {

namespace {

// 6-tetrahedra Kuhn decomposition of a unit cube with corners indexed:
// c0=(0,0,0), c1=(1,0,0), c2=(1,1,0), c3=(0,1,0),
// c4=(0,0,1), c5=(1,0,1), c6=(1,1,1), c7=(0,1,1)
constexpr std::array<std::array<int, 4>, 6> kCubeTets = {{
    {0, 5, 1, 6},
    {0, 1, 2, 6},
    {0, 2, 3, 6},
    {0, 3, 7, 6},
    {0, 7, 4, 6},
    {0, 4, 5, 6},
}};

inline glm::vec3 interp_vertex(
    const glm::vec3& p0, const glm::vec3& p1,
    f32 v0, f32 v1, f32 iso)
{
    const f32 denom = v1 - v0;
    if (std::abs(denom) < 1e-6f) {
        return 0.5f * (p0 + p1);
    }
    const f32 t = std::clamp((iso - v0) / denom, 0.0f, 1.0f);
    return p0 + t * (p1 - p0);
}

inline glm::vec3 interp_normal(
    const glm::vec3& n0, const glm::vec3& n1,
    f32 v0, f32 v1, f32 iso)
{
    const f32 denom = v1 - v0;
    const f32 t = (std::abs(denom) < 1e-6f) ? 0.5f : std::clamp((iso - v0) / denom, 0.0f, 1.0f);
    const glm::vec3 n = n0 + t * (n1 - n0);
    const f32 len = glm::length(n);
    return (len > 1e-6f) ? (n / len) : glm::vec3(0.0f, 1.0f, 0.0f);
}

void emit_tri(
    ReconstructedSurface& out,
    const glm::vec3& a, const glm::vec3& b, const glm::vec3& c,
    const glm::vec3& na, const glm::vec3& nb, const glm::vec3& nc,
    const glm::vec3& color)
{
    const u32 base = static_cast<u32>(out.vertices.size());
    rendering::Vertex va{}; va.pos = a; va.normal = na; va.color = glm::vec4(color, 1.0f);
    rendering::Vertex vb{}; vb.pos = b; vb.normal = nb; vb.color = glm::vec4(color, 1.0f);
    rendering::Vertex vc{}; vc.pos = c; vc.normal = nc; vc.color = glm::vec4(color, 1.0f);

    // Ensure consistent outward winding relative to gradient normal average
    const glm::vec3 face_n = glm::cross(b - a, c - a);
    const glm::vec3 avg_n = na + nb + nc;
    out.vertices.push_back(va);
    out.vertices.push_back(vb);
    out.vertices.push_back(vc);
    if (glm::dot(face_n, avg_n) >= 0.0f) {
        out.indices.push_back(base + 0);
        out.indices.push_back(base + 1);
        out.indices.push_back(base + 2);
    } else {
        out.indices.push_back(base + 0);
        out.indices.push_back(base + 2);
        out.indices.push_back(base + 1);
    }
}

void polygonize_tet(
    ReconstructedSurface& out,
    const std::array<glm::vec3, 4>& pos,
    const std::array<glm::vec3, 4>& nrm,
    const std::array<f32, 4>& val,
    f32 iso,
    const glm::vec3& color)
{
    int inside[4];
    int outside[4];
    int n_in = 0;
    int n_out = 0;

    for (int i = 0; i < 4; ++i) {
        if (val[i] >= iso) inside[n_in++] = i;
        else outside[n_out++] = i;
    }

    if (n_in == 0 || n_in == 4) return;

    auto edge_p = [&](int a, int b) { return interp_vertex(pos[a], pos[b], val[a], val[b], iso); };
    auto edge_n = [&](int a, int b) { return interp_normal(nrm[a], nrm[b], val[a], val[b], iso); };

    if (n_in == 1) {
        const int i0 = inside[0];
        const int o0 = outside[0], o1 = outside[1], o2 = outside[2];
        emit_tri(out,
                 edge_p(i0, o0), edge_p(i0, o1), edge_p(i0, o2),
                 edge_n(i0, o0), edge_n(i0, o1), edge_n(i0, o2),
                 color);
    } else if (n_in == 3) {
        const int o0 = outside[0];
        const int i0 = inside[0], i1 = inside[1], i2 = inside[2];
        emit_tri(out,
                 edge_p(o0, i0), edge_p(o0, i2), edge_p(o0, i1),
                 edge_n(o0, i0), edge_n(o0, i2), edge_n(o0, i1),
                 color);
    } else if (n_in == 2) {
        const int i0 = inside[0], i1 = inside[1];
        const int o0 = outside[0], o1 = outside[1];
        const glm::vec3 p00 = edge_p(i0, o0), p01 = edge_p(i0, o1);
        const glm::vec3 p10 = edge_p(i1, o0), p11 = edge_p(i1, o1);
        const glm::vec3 n00 = edge_n(i0, o0), n01 = edge_n(i0, o1);
        const glm::vec3 n10 = edge_n(i1, o0), n11 = edge_n(i1, o1);
        emit_tri(out, p00, p01, p11, n00, n01, n11, color);
        emit_tri(out, p00, p11, p10, n00, n11, n10, color);
    }
}

} // namespace

ReconstructedSurface SurfaceReconstructor::reconstruct(
    const std::vector<SimParticle>& particles,
    const SurfaceReconstructionParams& params) const
{
    ReconstructedSurface result;
    if (particles.empty() || params.nx < 2 || params.ny < 2 || params.nz < 2) {
        return result;
    }

    const i32 nx = params.nx;
    const i32 ny = params.ny;
    const i32 nz = params.nz;
    const size_t total_nodes = static_cast<size_t>(nx) * ny * nz;

    const glm::vec3 span = params.domain_max - params.domain_min;
    const glm::vec3 step{
        span.x / static_cast<f32>(nx - 1),
        span.y / static_cast<f32>(ny - 1),
        span.z / static_cast<f32>(nz - 1)
    };

    auto idx = [nx, ny](i32 x, i32 y, i32 z) -> size_t {
        return static_cast<size_t>(x) + static_cast<size_t>(nx) * (static_cast<size_t>(y) + static_cast<size_t>(ny) * static_cast<size_t>(z));
    };

    std::vector<f32> field(total_nodes, 0.0f);
    const f32 h = std::max(params.kernel_radius, 1e-3f);
    const f32 h2 = h * h;
    const f32 inv_h2 = 1.0f / h2;

    // Accumulate smooth isotropic metaball/kernel density field around each particle.
    for (const auto& p : particles) {
        const glm::vec3 pos(p.position.x, p.position.y, p.position.z);
        const i32 x0 = std::max(0, static_cast<i32>(std::floor((pos.x - h - params.domain_min.x) / step.x)));
        const i32 x1 = std::min(nx - 1, static_cast<i32>(std::ceil((pos.x + h - params.domain_min.x) / step.x)));
        const i32 y0 = std::max(0, static_cast<i32>(std::floor((pos.y - h - params.domain_min.y) / step.y)));
        const i32 y1 = std::min(ny - 1, static_cast<i32>(std::ceil((pos.y + h - params.domain_min.y) / step.y)));
        const i32 z0 = std::max(0, static_cast<i32>(std::floor((pos.z - h - params.domain_min.z) / step.z)));
        const i32 z1 = std::min(nz - 1, static_cast<i32>(std::ceil((pos.z + h - params.domain_min.z) / step.z)));

        for (i32 z = z0; z <= z1; ++z) {
            const f32 gz = params.domain_min.z + static_cast<f32>(z) * step.z;
            const f32 dz = gz - pos.z;
            for (i32 y = y0; y <= y1; ++y) {
                const f32 gy = params.domain_min.y + static_cast<f32>(y) * step.y;
                const f32 dy = gy - pos.y;
                for (i32 x = x0; x <= x1; ++x) {
                    const f32 gx = params.domain_min.x + static_cast<f32>(x) * step.x;
                    const f32 dx = gx - pos.x;
                    const f32 r2 = dx * dx + dy * dy + dz * dz;
                    if (r2 < h2) {
                        const f32 q = 1.0f - r2 * inv_h2;
                        field[idx(x, y, z)] += q * q * q; // Wyvill/Poly6 smooth falloff
                    }
                }
            }
        }
    }

    // Ensure outer grid shell is 0 so the extracted isosurface is always closed (never sliced open)
    for (i32 z = 0; z < nz; ++z) {
        for (i32 y = 0; y < ny; ++y) {
            for (i32 x = 0; x < nx; ++x) {
                if (x == 0 || x == nx - 1 || y == 0 || y == ny - 1 || z == 0 || z == nz - 1) {
                    field[idx(x, y, z)] = 0.0f;
                }
            }
        }
    }

    f32 fmin = std::numeric_limits<f32>::max();
    f32 fmax = std::numeric_limits<f32>::lowest();
    for (f32 v : field) {
        fmin = std::min(fmin, v);
        fmax = std::max(fmax, v);
    }
    result.min_field = (fmin == std::numeric_limits<f32>::max()) ? 0.0f : fmin;
    result.max_field = (fmax == std::numeric_limits<f32>::lowest()) ? 0.0f : fmax;

    // Precompute analytical central-difference gradient normals (-grad rho)
    std::vector<glm::vec3> normals(total_nodes, glm::vec3(0.0f, 1.0f, 0.0f));
    for (i32 z = 0; z < nz; ++z) {
        const i32 zm = std::max(0, z - 1);
        const i32 zp = std::min(nz - 1, z + 1);
        for (i32 y = 0; y < ny; ++y) {
            const i32 ym = std::max(0, y - 1);
            const i32 yp = std::min(ny - 1, y + 1);
            for (i32 x = 0; x < nx; ++x) {
                const i32 xm = std::max(0, x - 1);
                const i32 xp = std::min(nx - 1, x + 1);
                const glm::vec3 g{
                    -(field[idx(xp, y, z)] - field[idx(xm, y, z)]) / std::max(step.x, 1e-5f),
                    -(field[idx(x, yp, z)] - field[idx(x, ym, z)]) / std::max(step.y, 1e-5f),
                    -(field[idx(x, y, zp)] - field[idx(x, y, zm)]) / std::max(step.z, 1e-5f)
                };
                const f32 len = glm::length(g);
                if (len > 1e-6f) {
                    normals[idx(x, y, z)] = g / len;
                }
            }
        }
    }

    const glm::vec3 water_tint{0.08f, 0.36f, 0.52f};
    const f32 iso = params.iso_level;

    constexpr int off[8][3] = {
        {0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0},
        {0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1}
    };

    for (i32 z = 0; z < nz - 1; ++z) {
        for (i32 y = 0; y < ny - 1; ++y) {
            for (i32 x = 0; x < nx - 1; ++x) {
                std::array<glm::vec3, 8> cp{};
                std::array<glm::vec3, 8> cn{};
                std::array<f32, 8> cv{};
                bool has_in = false;
                bool has_out = false;
                for (int c = 0; c < 8; ++c) {
                    const i32 cx = x + off[c][0];
                    const i32 cy = y + off[c][1];
                    const i32 cz = z + off[c][2];
                    const size_t ni = idx(cx, cy, cz);
                    cp[c] = params.domain_min + glm::vec3(cx * step.x, cy * step.y, cz * step.z);
                    cn[c] = normals[ni];
                    cv[c] = field[ni];
                    if (cv[c] >= iso) has_in = true;
                    else has_out = true;
                }
                if (!has_in || !has_out) continue;
                ++result.active_cells;

                for (const auto& tet : kCubeTets) {
                    polygonize_tet(
                        result,
                        {cp[tet[0]], cp[tet[1]], cp[tet[2]], cp[tet[3]]},
                        {cn[tet[0]], cn[tet[1]], cn[tet[2]], cn[tet[3]]},
                        {cv[tet[0]], cv[tet[1]], cv[tet[2]], cv[tet[3]]},
                        iso,
                        water_tint);
                }
            }
        }
    }

    // Weld coincident vertices so adjacent triangles share vertices before Laplacian smoothing
    if (!result.empty()) {
        struct QuantKey {
            int64_t x, y, z;
            bool operator==(const QuantKey& o) const noexcept { return x == o.x && y == o.y && z == o.z; }
        };
        struct QuantHash {
            size_t operator()(const QuantKey& k) const noexcept {
                uint64_t h = static_cast<uint64_t>(k.x) * 73856093ULL;
                h ^= static_cast<uint64_t>(k.y) * 19349663ULL;
                h ^= static_cast<uint64_t>(k.z) * 83492791ULL;
                return static_cast<size_t>(h);
            }
        };

        std::unordered_map<QuantKey, u32, QuantHash> remap;
        remap.reserve(result.vertices.size());
        std::vector<rendering::Vertex> welded_verts;
        welded_verts.reserve(result.vertices.size() / 4);
        std::vector<u32> welded_indices;
        welded_indices.reserve(result.indices.size());

        auto get_or_add = [&](const rendering::Vertex& v) -> u32 {
            const QuantKey k{
                static_cast<int64_t>(std::llround(v.pos.x * 10000.0)),
                static_cast<int64_t>(std::llround(v.pos.y * 10000.0)),
                static_cast<int64_t>(std::llround(v.pos.z * 10000.0))
            };
            auto it = remap.find(k);
            if (it != remap.end()) return it->second;
            const u32 id = static_cast<u32>(welded_verts.size());
            remap.emplace(k, id);
            welded_verts.push_back(v);
            return id;
        };

        for (size_t i = 0; i + 2 < result.indices.size(); i += 3) {
            const u32 ia = get_or_add(result.vertices[result.indices[i + 0]]);
            const u32 ib = get_or_add(result.vertices[result.indices[i + 1]]);
            const u32 ic = get_or_add(result.vertices[result.indices[i + 2]]);
            if (ia != ib && ib != ic && ia != ic) {
                welded_indices.push_back(ia);
                welded_indices.push_back(ib);
                welded_indices.push_back(ic);
            }
        }
        result.vertices = std::move(welded_verts);
        result.indices = std::move(welded_indices);
    }

    if (params.smoothing_iterations > 0 && !result.empty()) {
        laplacian_smooth(result, params.smoothing_iterations);
    }

    return result;
}

void SurfaceReconstructor::laplacian_smooth(ReconstructedSurface& surface, i32 iterations, f32 lambda) {
    const size_t vcount = surface.vertices.size();
    if (vcount == 0 || surface.indices.empty() || iterations <= 0) return;

    std::vector<glm::vec3> sum(vcount);
    std::vector<u32> count(vcount);

    for (i32 it = 0; it < iterations; ++it) {
        std::fill(sum.begin(), sum.end(), glm::vec3(0.0f));
        std::fill(count.begin(), count.end(), 0u);

        for (size_t i = 0; i + 2 < surface.indices.size(); i += 3) {
            const u32 a = surface.indices[i];
            const u32 b = surface.indices[i + 1];
            const u32 c = surface.indices[i + 2];
            const glm::vec3& pa = surface.vertices[a].pos;
            const glm::vec3& pb = surface.vertices[b].pos;
            const glm::vec3& pc = surface.vertices[c].pos;
            sum[a] += pb + pc; count[a] += 2;
            sum[b] += pa + pc; count[b] += 2;
            sum[c] += pa + pb; count[c] += 2;
        }

        for (size_t i = 0; i < vcount; ++i) {
            if (count[i] > 0) {
                const glm::vec3 avg = sum[i] / static_cast<f32>(count[i]);
                surface.vertices[i].pos += lambda * (avg - surface.vertices[i].pos);
            }
        }
    }

    // Recompute smooth area-weighted vertex normals
    std::fill(sum.begin(), sum.end(), glm::vec3(0.0f));
    for (size_t i = 0; i + 2 < surface.indices.size(); i += 3) {
        const u32 a = surface.indices[i];
        const u32 b = surface.indices[i + 1];
        const u32 c = surface.indices[i + 2];
        const glm::vec3 fn = glm::cross(
            surface.vertices[b].pos - surface.vertices[a].pos,
            surface.vertices[c].pos - surface.vertices[a].pos);
        sum[a] += fn;
        sum[b] += fn;
        sum[c] += fn;
    }
    for (size_t i = 0; i < vcount; ++i) {
        const f32 len = glm::length(sum[i]);
        if (len > 1e-6f) {
            surface.vertices[i].normal = sum[i] / len;
        }
    }
}

} // namespace aqua
