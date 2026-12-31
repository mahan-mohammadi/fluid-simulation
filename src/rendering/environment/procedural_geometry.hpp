#pragma once

#include "core/types.hpp"

#include <string>
#include <vector>

namespace aqua::rendering {

enum class EnvironmentMaterialType : u32 {
    Concrete = 0,
    BrushedSteel = 1,
    LaboratoryGlass = 2,
    MeasurementPlate = 3
};

struct PbrMaterialParams {
    EnvironmentMaterialType type{EnvironmentMaterialType::Concrete};
    Vec3 albedo{0.48f, 0.50f, 0.52f};
    f32 metallic{0.0f};
    f32 roughness{0.82f};
    f32 opacity{1.0f};
};

struct Vertex {
    Vec3 pos{0.0f};
    Vec3 normal{0.0f, 1.0f, 0.0f};
    Vec2 uv{0.0f};
    Vec4 color{1.0f};
};

struct MeshData {
    std::string name{};
    std::vector<Vertex> vertices{};
    std::vector<u32> indices{};
    PbrMaterialParams material{};
};

PbrMaterialParams make_pbr_material(EnvironmentMaterialType type) noexcept;

// Generates a concrete dam-break flume (floor, side walls, back wall, removable gate, ruler strip, ribs)
std::vector<MeshData> generate_dam_break_flume(
    const Vec3& inner_size = Vec3(4.0f, 2.0f, 1.6f),
    f32 wall_thickness = 0.12f,
    f32 gate_x_ratio = 0.30f
);

// Generates a transparent laboratory glass tank (floor, 4 glass walls, steel corner frame)
std::vector<MeshData> generate_glass_tank(
    const Vec3& inner_size = Vec3(2.4f, 1.8f, 2.4f),
    f32 glass_thickness = 0.04f
);

// Generates a rectangular channel with submerged flow obstacles (for Poiseuille / Free-Surface Flow)
std::vector<MeshData> generate_channel_with_obstacles(
    const Vec3& inner_size = Vec3(5.0f, 1.4f, 1.8f),
    f32 wall_thickness = 0.10f
);

} // namespace aqua::rendering
