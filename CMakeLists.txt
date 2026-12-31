cmake_minimum_required(VERSION 3.20)
project(aqua VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(AQUA_BUILD_TESTS "Build unit tests" ON)
option(AQUA_ENABLE_VALIDATION "Enable Vulkan validation layers in debug builds" ON)

find_package(Vulkan REQUIRED)
find_package(glfw3 3.3 REQUIRED)
find_package(glm REQUIRED)

# Shader compiler discovery
find_program(GLSLC_EXECUTABLE glslc HINTS "${Vulkan_GLSLC_EXECUTABLE}")
find_program(GLSLANG_EXECUTABLE glslangValidator HINTS "${Vulkan_GLSLANG_VALIDATOR_EXECUTABLE}")

if(GLSLC_EXECUTABLE)
    message(STATUS "Using glslc: ${GLSLC_EXECUTABLE}")
elseif(GLSLANG_EXECUTABLE)
    message(STATUS "Using glslangValidator: ${GLSLANG_EXECUTABLE}")
else()
    message(WARNING "Neither glslc nor glslangValidator found; shaders will not be compiled.")
endif()

set(SHADER_OUTPUT_DIR "${CMAKE_BINARY_DIR}/shaders")
file(MAKE_DIRECTORY "${SHADER_OUTPUT_DIR}")

file(GLOB_RECURSE SHADER_SOURCES
    "${CMAKE_SOURCE_DIR}/shaders/*.vert"
    "${CMAKE_SOURCE_DIR}/shaders/*.frag"
    "${CMAKE_SOURCE_DIR}/shaders/*.comp"
    "${CMAKE_SOURCE_DIR}/shaders/*.geom"
)

set(SPV_OUTPUTS "")
foreach(SHADER ${SHADER_SOURCES})
    file(RELATIVE_PATH SHADER_REL "${CMAKE_SOURCE_DIR}/shaders" "${SHADER}")
    set(SPV_OUT "${SHADER_OUTPUT_DIR}/${SHADER_REL}.spv")
    get_filename_component(SPV_DIR "${SPV_OUT}" DIRECTORY)
    file(MAKE_DIRECTORY "${SPV_DIR}")
    if(GLSLC_EXECUTABLE)
        add_custom_command(
            OUTPUT "${SPV_OUT}"
            COMMAND "${GLSLC_EXECUTABLE}" -o "${SPV_OUT}" "${SHADER}"
            DEPENDS "${SHADER}"
            COMMENT "Compiling shader ${SHADER_REL}"
            VERBATIM
        )
        list(APPEND SPV_OUTPUTS "${SPV_OUT}")
    elseif(GLSLANG_EXECUTABLE)
        add_custom_command(
            OUTPUT "${SPV_OUT}"
            COMMAND "${GLSLANG_EXECUTABLE}" -V -o "${SPV_OUT}" "${SHADER}"
            DEPENDS "${SHADER}"
            COMMENT "Compiling shader ${SHADER_REL}"
            VERBATIM
        )
        list(APPEND SPV_OUTPUTS "${SPV_OUT}")
    endif()
endforeach()

add_custom_target(aqua_shaders DEPENDS ${SPV_OUTPUTS})

# Core & Vulkan library
set(AQUA_CORE_SOURCES
    src/vulkan/vk_context.cpp
    src/vulkan/vk_buffer.cpp
    src/vulkan/vk_image.cpp
    src/vulkan/vk_shader.cpp
    src/vulkan/vk_swapchain.cpp
    src/vulkan/vk_pipeline.cpp

    src/physics/particles/particle_system.cpp
    src/physics/collisions/collision_system.cpp
    src/physics/solvers/sph_solver.cpp
    src/physics/analysis/probe_exporter.cpp

    src/rendering/passes/render_pass_graph.cpp
    src/rendering/materials/water_material.cpp
    src/rendering/effects/cinematic_effects.cpp
    src/rendering/environment/procedural_geometry.cpp
    src/rendering/surface/surface_reconstructor.cpp

    src/camera/camera.cpp
    src/input/input_manager.cpp
    src/scenes/scene_manager.cpp
    src/ui/hud_state.cpp
)

add_library(aqua_core STATIC ${AQUA_CORE_SOURCES})
target_include_directories(aqua_core PUBLIC "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(aqua_core PUBLIC
    Vulkan::Vulkan
    glfw
    glm::glm
)
target_compile_definitions(aqua_core PUBLIC
    AQUA_SHADER_DIR="${SHADER_OUTPUT_DIR}"
    $<$<AND:$<BOOL:${AQUA_ENABLE_VALIDATION}>,$<CONFIG:Debug>>:AQUA_ENABLE_VALIDATION_LAYERS=1>
)
target_compile_options(aqua_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)

# Main executable
add_executable(aqua src/main.cpp)
target_link_libraries(aqua PRIVATE aqua_core)
add_dependencies(aqua aqua_shaders)

# Standalone offscreen Vulkan PBR renderer (captures real GPU frames)
add_executable(aqua_render tools/render_pbr.cpp)
target_link_libraries(aqua_render PRIVATE aqua_core)
add_dependencies(aqua_render aqua_shaders)

if(AQUA_BUILD_TESTS)
    find_package(GTest QUIET)
    if(GTest_FOUND)
        enable_testing()
        file(GLOB_RECURSE TEST_SOURCES "${CMAKE_SOURCE_DIR}/tests/*.cpp")
        if(TEST_SOURCES)
            add_executable(aqua_tests ${TEST_SOURCES})
            target_link_libraries(aqua_tests PRIVATE aqua_core GTest::gtest_main)
            include(GoogleTest)
            gtest_discover_tests(aqua_tests)
        endif()
    else()
        message(STATUS "GTest not found; skipping unit test target.")
    endif()
endif()
