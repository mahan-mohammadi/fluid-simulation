#include "rendering/environment/procedural_geometry.hpp"

#include <array>

namespace aqua::rendering {

namespace {

void append_box(MeshData& mesh, const Vec3& center, const Vec3& half_extents, const Vec4& color) {
    const Vec3 p0 = center + Vec3(-half_extents.x, -half_extents.y, -half_extents.z);
    const Vec3 p1 = center + Vec3( half_extents.x, -half_extents.y, -half_extents.z);
    const Vec3 p2 = center + Vec3( half_extents.x,  half_extents.y, -half_extents.z);
    const Vec3 p3 = center + Vec3(-half_extents.x,  half_extents.y, -half_extents.z);
    const Vec3 p4 = center + Vec3(-half_extents.x, -half_extents.y,  half_extents.z);
    const Vec3 p5 = center + Vec3( half_extents.x, -half_extents.y,  half_extents.z);
    const Vec3 p6 = center + Vec3( half_extents.x,  half_extents.y,  half_extents.z);
    const Vec3 p7 = center + Vec3(-half_extents.x,  half_extents.y,  half_extents.z);

    struct Face {
        std::array<Vec3, 4> corners;
        Vec3 normal;
    };

    const std::array<Face, 6> faces = {{
        {{p4, p5, p6, p7}, Vec3( 0.0f,  0.0f,  1.0f)}, // +Z
        {{p1, p0, p3, p2}, Vec3( 0.0f,  0.0f, -1.0f)}, // -Z
        {{p5, p1, p2, p6}, Vec3( 1.0f,  0.0f,  0.0f)}, // +X
        {{p0, p4, p7, p3}, Vec3(-1.0f,  0.0f,  0.0f)}, // -X
        {{p7, p6, p2, p3}, Vec3( 0.0f,  1.0f,  0.0f)}, // +Y
        {{p0, p1, p5, p4}, Vec3( 0.0f, -1.0f,  0.0f)}  // -Y
    }};

    const std::array<Vec2, 4> uvs = {
        Vec2(0.0f, 0.0f), Vec2(1.0f, 0.0f), Vec2(1.0f, 1.0f), Vec2(0.0f, 1.0f)
    };

    for (const auto& face : faces) {
        const u32 base = static_cast<u32>(mesh.vertices.size());
        for (usize i = 0; i < 4; ++i) {
            mesh.vertices.push_back(Vertex{
                .pos = face.corners[i],
                .normal = face.normal,
                .uv = uvs[i],
                .color = color
            });
        }
        mesh.indices.push_back(base + 0);
        mesh.indices.push_back(base + 1);
        mesh.indices.push_back(base + 2);
        mesh.indices.push_back(base + 0);
        mesh.indices.push_back(base + 2);
        mesh.indices.push_back(base + 3);
    }
}

} // namespace

PbrMaterialParams make_pbr_material(EnvironmentMaterialType type) noexcept {
    switch (type) {
        case EnvironmentMaterialType::Concrete:
            return PbrMaterialParams{type, Vec3(0.42f, 0.44f, 0.46f), 0.0f, 0.85f, 1.0f};
        case EnvironmentMaterialType::BrushedSteel:
            return PbrMaterialParams{type, Vec3(0.62f, 0.65f, 0.68f), 0.90f, 0.34f, 1.0f};
        case EnvironmentMaterialType::LaboratoryGlass:
            return PbrMaterialParams{type, Vec3(0.76f, 0.86f, 0.90f), 0.0f, 0.06f, 0.22f};
        case EnvironmentMaterialType::MeasurementPlate:
            return PbrMaterialParams{type, Vec3(0.24f, 0.27f, 0.30f), 0.15f, 0.52f, 1.0f};
    }
    return PbrMaterialParams{};
}

std::vector<MeshData> generate_dam_break_flume(
    const Vec3& inner_size,
    f32 wall_thickness,
    f32 gate_x_ratio
) {
    std::vector<MeshData> meshes;
    const f32 hx = inner_size.x * 0.5f;
    const f32 hy = inner_size.y * 0.5f;
    const f32 hz = inner_size.z * 0.5f;
    const f32 wt = wall_thickness;

    MeshData concrete;
    concrete.name = "DamBreakFlumeConcrete";
    concrete.material = make_pbr_material(EnvironmentMaterialType::Concrete);
    const Vec4 c_col(concrete.material.albedo, 1.0f);

    // Floor
    append_box(concrete, Vec3(0.0f, -wt * 0.5f, 0.0f), Vec3(hx + wt, wt * 0.5f, hz + wt), c_col);
    // Back wall (-Z)
    append_box(concrete, Vec3(0.0f, hy, -hz - wt * 0.5f), Vec3(hx + wt, hy, wt * 0.5f), c_col);
    // Left wall (-X)
    append_box(concrete, Vec3(-hx - wt * 0.5f, hy, 0.0f), Vec3(wt * 0.5f, hy, hz + wt), c_col);
    // Right wall (+X)
    append_box(concrete, Vec3(hx + wt * 0.5f, hy, 0.0f), Vec3(wt * 0.5f, hy, hz + wt), c_col);
    // Structural ribs along back wall
    for (int i = -2; i <= 2; ++i) {
        const f32 rx = (hx * 0.78f) * (static_cast<f32>(i) / 2.0f);
        append_box(concrete, Vec3(rx, hy, -hz - wt - 0.04f), Vec3(0.05f, hy, 0.04f), c_col);
    }
    meshes.push_back(std::move(concrete));

    // Brushed steel removable dam gate
    MeshData gate;
    gate.name = "DamBreakGate";
    gate.material = make_pbr_material(EnvironmentMaterialType::BrushedSteel);
    const f32 gate_x = -hx + inner_size.x * gate_x_ratio;
    append_box(gate, Vec3(gate_x, hy, 0.0f), Vec3(0.025f, hy, hz), Vec4(gate.material.albedo, 1.0f));
    meshes.push_back(std::move(gate));

    // Measurement ruler strip along back wall
    MeshData ruler;
    ruler.name = "FlumeRulerStrip";
    ruler.material = make_pbr_material(EnvironmentMaterialType::MeasurementPlate);
    append_box(ruler, Vec3(0.0f, 0.06f, -hz + 0.006f), Vec3(hx, 0.05f, 0.006f), Vec4(ruler.material.albedo, 1.0f));
    meshes.push_back(std::move(ruler));

    return meshes;
}

std::vector<MeshData> generate_glass_tank(const Vec3& inner_size, f32 glass_thickness) {
    std::vector<MeshData> meshes;
    const f32 hx = inner_size.x * 0.5f;
    const f32 hy = inner_size.y * 0.5f;
    const f32 hz = inner_size.z * 0.5f;
    const f32 gt = glass_thickness;

    MeshData glass;
    glass.name = "LaboratoryGlassPanels";
    glass.material = make_pbr_material(EnvironmentMaterialType::LaboratoryGlass);
    const Vec4 g_col(glass.material.albedo, glass.material.opacity);

    append_box(glass, Vec3(0.0f, hy,  hz + gt * 0.5f), Vec3(hx, hy, gt * 0.5f), g_col);
    append_box(glass, Vec3(0.0f, hy, -hz - gt * 0.5f), Vec3(hx, hy, gt * 0.5f), g_col);
    append_box(glass, Vec3( hx + gt * 0.5f, hy, 0.0f), Vec3(gt * 0.5f, hy, hz), g_col);
    append_box(glass, Vec3(-hx - gt * 0.5f, hy, 0.0f), Vec3(gt * 0.5f, hy, hz), g_col);
    meshes.push_back(std::move(glass));

    MeshData frame;
    frame.name = "TankSteelFrame";
    frame.material = make_pbr_material(EnvironmentMaterialType::BrushedSteel);
    const Vec4 f_col(frame.material.albedo, 1.0f);
    // Base plate
    append_box(frame, Vec3(0.0f, -0.04f, 0.0f), Vec3(hx + gt * 2.0f, 0.04f, hz + gt * 2.0f), f_col);
    // Corner posts
    const f32 post_r = 0.03f;
    append_box(frame, Vec3(-hx - gt, hy, -hz - gt), Vec3(post_r, hy, post_r), f_col);
    append_box(frame, Vec3( hx + gt, hy, -hz - gt), Vec3(post_r, hy, post_r), f_col);
    append_box(frame, Vec3(-hx - gt, hy,  hz + gt), Vec3(post_r, hy, post_r), f_col);
    append_box(frame, Vec3( hx + gt, hy,  hz + gt), Vec3(post_r, hy, post_r), f_col);
    meshes.push_back(std::move(frame));

    return meshes;
}

std::vector<MeshData> generate_channel_with_obstacles(const Vec3& inner_size, f32 wall_thickness) {
    std::vector<MeshData> meshes;
    const f32 hx = inner_size.x * 0.5f;
    const f32 hy = inner_size.y * 0.5f;
    const f32 hz = inner_size.z * 0.5f;
    const f32 wt = wall_thickness;

    MeshData concrete;
    concrete.name = "ChannelWalls";
    concrete.material = make_pbr_material(EnvironmentMaterialType::Concrete);
    const Vec4 c_col(concrete.material.albedo, 1.0f);

    append_box(concrete, Vec3(0.0f, -wt * 0.5f, 0.0f), Vec3(hx, wt * 0.5f, hz + wt), c_col);
    append_box(concrete, Vec3(0.0f, hy, -hz - wt * 0.5f), Vec3(hx, hy, wt * 0.5f), c_col);
    append_box(concrete, Vec3(0.0f, hy,  hz + wt * 0.5f), Vec3(hx, hy, wt * 0.5f), c_col);
    meshes.push_back(std::move(concrete));

    MeshData obstacles;
    obstacles.name = "ChannelObstacles";
    obstacles.material = make_pbr_material(EnvironmentMaterialType::BrushedSteel);
    const Vec4 o_col(obstacles.material.albedo, 1.0f);

    // Two staggered rectangular piers simulating flow deflection
    append_box(obstacles, Vec3(-hx * 0.25f, hy * 0.55f, -hz * 0.35f), Vec3(0.18f, hy * 0.55f, 0.22f), o_col);
    append_box(obstacles, Vec3( hx * 0.20f, hy * 0.55f,  hz * 0.32f), Vec3(0.18f, hy * 0.55f, 0.22f), o_col);
    meshes.push_back(std::move(obstacles));

    return meshes;
}

} // namespace aqua::rendering
