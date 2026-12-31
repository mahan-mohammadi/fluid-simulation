#pragma once

#include <cstdint>
#include <cstddef>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace aqua {

using u8  = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

using i8  = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;

using f32 = float;
using f64 = double;

using usize = std::size_t;

using Vec2 = glm::vec2;
using Vec3 = glm::vec3;
using Vec4 = glm::vec4;
using IVec2 = glm::ivec2;
using IVec3 = glm::ivec3;
using UVec3 = glm::uvec3;
using Mat3 = glm::mat3;
using Mat4 = glm::mat4;
using Quat = glm::quat;

struct alignas(16) Particle {
    Vec4 position{0.0f, 0.0f, 0.0f, 1.0f}; // xyz = position, w = inverse mass or phase
    Vec4 velocity{0.0f, 0.0f, 0.0f, 0.0f}; // xyz = velocity, w = speed/lifetime
    Vec4 density{0.0f, 0.0f, 0.0f, 0.0f};  // x = density, y = pressure, z = viscosity, w = unused
};

struct AABB {
    Vec3 min{0.0f};
    Vec3 max{0.0f};

    [[nodiscard]] Vec3 center() const noexcept { return (min + max) * 0.5f; }
    [[nodiscard]] Vec3 extent() const noexcept { return max - min; }
};

} // namespace aqua
