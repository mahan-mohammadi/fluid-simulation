#include "core/logger.hpp"
#include "physics/solvers/sph_solver.hpp"
#include "rendering/environment/procedural_geometry.hpp"
#include "rendering/surface/surface_reconstructor.hpp"
#include "vulkan/vk_shader.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vulkan/vulkan.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr uint32_t kWidth = 1280;
constexpr uint32_t kHeight = 720;

struct PushConstants {
    glm::mat4 viewProj;
    glm::mat4 model;
    glm::vec4 cameraPosAndIsWater;
    glm::vec4 lightDirAndIntensity;
};

void check_vk(VkResult res, const char* msg) {
    if (res != VK_SUCCESS) {
        throw std::runtime_error(std::string(msg) + " (VkResult=" + std::to_string(res) + ")");
    }
}

uint32_t find_memory_type(VkPhysicalDevice phys, uint32_t filter, VkMemoryPropertyFlags props) {
    VkPhysicalDeviceMemoryProperties mem_props{};
    vkGetPhysicalDeviceMemoryProperties(phys, &mem_props);
    for (uint32_t i = 0; i < mem_props.memoryTypeCount; ++i) {
        if ((filter & (1u << i)) && (mem_props.memoryTypes[i].propertyFlags & props) == props) {
            return i;
        }
    }
    throw std::runtime_error("Failed to find suitable Vulkan memory type.");
}

struct SimpleBuffer {
    VkBuffer buffer{VK_NULL_HANDLE};
    VkDeviceMemory memory{VK_NULL_HANDLE};
    VkDeviceSize size{0};

    void create(VkDevice dev, VkPhysicalDevice phys, VkDeviceSize sz, VkBufferUsageFlags usage, VkMemoryPropertyFlags props) {
        size = sz;
        VkBufferCreateInfo bi{};
        bi.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bi.size = sz;
        bi.usage = usage;
        bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        check_vk(vkCreateBuffer(dev, &bi, nullptr, &buffer), "vkCreateBuffer");
        VkMemoryRequirements mr{};
        vkGetBufferMemoryRequirements(dev, buffer, &mr);
        VkMemoryAllocateInfo ai{};
        ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        ai.allocationSize = mr.size;
        ai.memoryTypeIndex = find_memory_type(phys, mr.memoryTypeBits, props);
        check_vk(vkAllocateMemory(dev, &ai, nullptr, &memory), "vkAllocateMemory");
        check_vk(vkBindBufferMemory(dev, buffer, memory, 0), "vkBindBufferMemory");
    }

    void upload(VkDevice dev, const void* data, VkDeviceSize sz) const {
        void* mapped = nullptr;
        check_vk(vkMapMemory(dev, memory, 0, sz, 0, &mapped), "vkMapMemory");
        std::memcpy(mapped, data, static_cast<size_t>(sz));
        vkUnmapMemory(dev, memory);
    }

    void destroy(VkDevice dev) {
        if (buffer != VK_NULL_HANDLE) vkDestroyBuffer(dev, buffer, nullptr);
        if (memory != VK_NULL_HANDLE) vkFreeMemory(dev, memory, nullptr);
        buffer = VK_NULL_HANDLE;
        memory = VK_NULL_HANDLE;
    }
};

struct SimpleImage {
    VkImage image{VK_NULL_HANDLE};
    VkDeviceMemory memory{VK_NULL_HANDLE};
    VkImageView view{VK_NULL_HANDLE};

    void create(VkDevice dev, VkPhysicalDevice phys, uint32_t w, uint32_t h,
                VkFormat fmt, VkImageUsageFlags usage, VkImageAspectFlags aspect) {
        VkImageCreateInfo ii{};
        ii.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        ii.imageType = VK_IMAGE_TYPE_2D;
        ii.extent = {w, h, 1};
        ii.mipLevels = 1;
        ii.arrayLayers = 1;
        ii.format = fmt;
        ii.tiling = VK_IMAGE_TILING_OPTIMAL;
        ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        ii.usage = usage;
        ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        check_vk(vkCreateImage(dev, &ii, nullptr, &image), "vkCreateImage");

        VkMemoryRequirements mr{};
        vkGetImageMemoryRequirements(dev, image, &mr);
        VkMemoryAllocateInfo ai{};
        ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        ai.allocationSize = mr.size;
        ai.memoryTypeIndex = find_memory_type(phys, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        check_vk(vkAllocateMemory(dev, &ai, nullptr, &memory), "vkAllocateMemory(image)");
        check_vk(vkBindImageMemory(dev, image, memory, 0), "vkBindImageMemory");

        VkImageViewCreateInfo vi{};
        vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = fmt;
        vi.subresourceRange.aspectMask = aspect;
        vi.subresourceRange.levelCount = 1;
        vi.subresourceRange.layerCount = 1;
        check_vk(vkCreateImageView(dev, &vi, nullptr, &view), "vkCreateImageView");
    }

    void destroy(VkDevice dev) {
        if (view != VK_NULL_HANDLE) vkDestroyImageView(dev, view, nullptr);
        if (image != VK_NULL_HANDLE) vkDestroyImage(dev, image, nullptr);
        if (memory != VK_NULL_HANDLE) vkFreeMemory(dev, memory, nullptr);
        view = VK_NULL_HANDLE;
        image = VK_NULL_HANDLE;
        memory = VK_NULL_HANDLE;
    }
};

void write_ppm(const std::string& path, const uint8_t* rgba, uint32_t w, uint32_t h) {
    std::ofstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("Cannot open " + path);
    f << "P6\n" << w << " " << h << "\n255\n";
    for (uint32_t i = 0; i < w * h; ++i) {
        f.put(static_cast<char>(rgba[i * 4 + 0]));
        f.put(static_cast<char>(rgba[i * 4 + 1]));
        f.put(static_cast<char>(rgba[i * 4 + 2]));
    }
}

std::vector<aqua::SimParticle> init_dam_break_particles() {
    std::vector<aqua::SimParticle> pts;
    const float spacing = 0.14f;
    for (float x = -1.85f; x <= -0.65f; x += spacing) {
        for (float y = 0.08f; y <= 1.45f; y += spacing) {
            for (float z = -0.65f; z <= 0.65f; z += spacing) {
                aqua::SimParticle p{};
                p.position = glm::vec4(x, y, z, 1.0f);
                p.velocity = glm::vec4(0.0f);
                pts.push_back(p);
            }
        }
    }
    return pts;
}

} // namespace

int main(int argc, char** argv) {
    const std::string out_dir = (argc > 1) ? argv[1] : "docs/media/raw";
    std::filesystem::create_directories(out_dir);

    // 1. Headless Vulkan instance
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "AQUA PBR Renderer";
    app.apiVersion = VK_API_VERSION_1_2;

    VkInstanceCreateInfo ici{};
    ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ici.pApplicationInfo = &app;

    VkInstance instance = VK_NULL_HANDLE;
    check_vk(vkCreateInstance(&ici, nullptr, &instance), "vkCreateInstance");

    uint32_t dev_count = 0;
    vkEnumeratePhysicalDevices(instance, &dev_count, nullptr);
    if (dev_count == 0) {
        std::cerr << "No Vulkan physical devices found.\n";
        return 1;
    }
    std::vector<VkPhysicalDevice> devs(dev_count);
    vkEnumeratePhysicalDevices(instance, &dev_count, devs.data());
    VkPhysicalDevice phys = devs[0];
    VkPhysicalDeviceProperties props{};
    for (auto d : devs) {
        VkPhysicalDeviceProperties p{};
        vkGetPhysicalDeviceProperties(d, &p);
        if (p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            phys = d;
            props = p;
            break;
        }
        props = p;
    }
    std::cout << "[aqua_render] GPU: " << props.deviceName << "\n";

    // Graphics queue family
    uint32_t qf_count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(phys, &qf_count, nullptr);
    std::vector<VkQueueFamilyProperties> qfs(qf_count);
    vkGetPhysicalDeviceQueueFamilyProperties(phys, &qf_count, qfs.data());
    uint32_t gfx_qf = 0;
    for (uint32_t i = 0; i < qf_count; ++i) {
        if (qfs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            gfx_qf = i;
            break;
        }
    }

    float q_prio = 1.0f;
    VkDeviceQueueCreateInfo qci{};
    qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qci.queueFamilyIndex = gfx_qf;
    qci.queueCount = 1;
    qci.pQueuePriorities = &q_prio;

    VkDeviceCreateInfo dci{};
    dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;

    VkDevice dev = VK_NULL_HANDLE;
    check_vk(vkCreateDevice(phys, &dci, nullptr, &dev), "vkCreateDevice");

    VkQueue queue = VK_NULL_HANDLE;
    vkGetDeviceQueue(dev, gfx_qf, 0, &queue);

    VkCommandPoolCreateInfo cpci{};
    cpci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cpci.queueFamilyIndex = gfx_qf;
    cpci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    VkCommandPool cmd_pool = VK_NULL_HANDLE;
    check_vk(vkCreateCommandPool(dev, &cpci, nullptr, &cmd_pool), "vkCreateCommandPool");

    // 2. Offscreen color + depth attachments
    SimpleImage color_img, depth_img;
    color_img.create(dev, phys, kWidth, kHeight, VK_FORMAT_R8G8B8A8_UNORM,
                     VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                     VK_IMAGE_ASPECT_COLOR_BIT);
    depth_img.create(dev, phys, kWidth, kHeight, VK_FORMAT_D32_SFLOAT,
                     VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                     VK_IMAGE_ASPECT_DEPTH_BIT);

    // 3. Render pass
    VkAttachmentDescription atts[2]{};
    atts[0].format = VK_FORMAT_R8G8B8A8_UNORM;
    atts[0].samples = VK_SAMPLE_COUNT_1_BIT;
    atts[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    atts[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    atts[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    atts[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    atts[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    atts[0].finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;

    atts[1].format = VK_FORMAT_D32_SFLOAT;
    atts[1].samples = VK_SAMPLE_COUNT_1_BIT;
    atts[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    atts[1].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    atts[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    atts[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    atts[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    atts[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference color_ref{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkAttachmentReference depth_ref{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};

    VkSubpassDescription sub{};
    sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount = 1;
    sub.pColorAttachments = &color_ref;
    sub.pDepthStencilAttachment = &depth_ref;

    VkRenderPassCreateInfo rpci{};
    rpci.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rpci.attachmentCount = 2;
    rpci.pAttachments = atts;
    rpci.subpassCount = 1;
    rpci.pSubpasses = &sub;

    VkRenderPass render_pass = VK_NULL_HANDLE;
    check_vk(vkCreateRenderPass(dev, &rpci, nullptr, &render_pass), "vkCreateRenderPass");

    VkImageView fb_views[2] = {color_img.view, depth_img.view};
    VkFramebufferCreateInfo fbci{};
    fbci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    fbci.renderPass = render_pass;
    fbci.attachmentCount = 2;
    fbci.pAttachments = fb_views;
    fbci.width = kWidth;
    fbci.height = kHeight;
    fbci.layers = 1;
    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    check_vk(vkCreateFramebuffer(dev, &fbci, nullptr, &framebuffer), "vkCreateFramebuffer");

    // 4. Shaders & pipeline layout
    auto load_spv = [&](const std::string& path) -> VkShaderModule {
        std::ifstream f(path, std::ios::ate | std::ios::binary);
        if (!f) throw std::runtime_error("Cannot open SPIR-V: " + path);
        const size_t sz = static_cast<size_t>(f.tellg());
        std::vector<char> buf(sz);
        f.seekg(0);
        f.read(buf.data(), static_cast<std::streamsize>(sz));
        VkShaderModuleCreateInfo smci{};
        smci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        smci.codeSize = buf.size();
        smci.pCode = reinterpret_cast<const uint32_t*>(buf.data());
        VkShaderModule mod = VK_NULL_HANDLE;
        check_vk(vkCreateShaderModule(dev, &smci, nullptr, &mod), "vkCreateShaderModule");
        return mod;
    };

    const std::string sdir = AQUA_SHADER_DIR;
    VkShaderModule vert_mod = load_spv(sdir + "/rendering/mesh_pbr.vert.spv");
    VkShaderModule frag_mod = load_spv(sdir + "/rendering/mesh_pbr.frag.spv");

    VkPushConstantRange pcr{};
    pcr.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pcr.offset = 0;
    pcr.size = sizeof(PushConstants);

    VkPipelineLayoutCreateInfo plci{};
    plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    plci.pushConstantRangeCount = 1;
    plci.pPushConstantRanges = &pcr;
    VkPipelineLayout pipe_layout = VK_NULL_HANDLE;
    check_vk(vkCreatePipelineLayout(dev, &plci, nullptr, &pipe_layout), "vkCreatePipelineLayout");

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert_mod;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag_mod;
    stages[1].pName = "main";

    VkVertexInputBindingDescription binding{0, sizeof(aqua::rendering::Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attrs[4]{};
    attrs[0] = {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(aqua::rendering::Vertex, pos)};
    attrs[1] = {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(aqua::rendering::Vertex, normal)};
    attrs[2] = {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(aqua::rendering::Vertex, uv)};
    attrs[3] = {3, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(aqua::rendering::Vertex, color)};

    VkPipelineVertexInputStateCreateInfo vi{};
    vi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vi.vertexBindingDescriptionCount = 1;
    vi.pVertexBindingDescriptions = &binding;
    vi.vertexAttributeDescriptionCount = 4;
    vi.pVertexAttributeDescriptions = attrs;

    VkPipelineInputAssemblyStateCreateInfo ia{};
    ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkViewport vp{0.0f, 0.0f, static_cast<float>(kWidth), static_cast<float>(kHeight), 0.0f, 1.0f};
    VkRect2D sc{{0, 0}, {kWidth, kHeight}};
    VkPipelineViewportStateCreateInfo vps{};
    vps.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vps.viewportCount = 1;
    vps.pViewports = &vp;
    vps.scissorCount = 1;
    vps.pScissors = &sc;

    VkPipelineRasterizationStateCreateInfo rs{};
    rs.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo ms{};
    ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo ds{};
    ds.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    ds.depthTestEnable = VK_TRUE;
    ds.depthWriteEnable = VK_TRUE;
    ds.depthCompareOp = VK_COMPARE_OP_LESS;

    VkPipelineColorBlendAttachmentState cba{};
    cba.blendEnable = VK_TRUE;
    cba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    cba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    cba.colorBlendOp = VK_BLEND_OP_ADD;
    cba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    cba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    cba.alphaBlendOp = VK_BLEND_OP_ADD;
    cba.colorWriteMask = 0xF;

    VkPipelineColorBlendStateCreateInfo cb{};
    cb.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    cb.attachmentCount = 1;
    cb.pAttachments = &cba;

    VkGraphicsPipelineCreateInfo gpci{};
    gpci.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    gpci.stageCount = 2;
    gpci.pStages = stages;
    gpci.pVertexInputState = &vi;
    gpci.pInputAssemblyState = &ia;
    gpci.pViewportState = &vps;
    gpci.pRasterizationState = &rs;
    gpci.pMultisampleState = &ms;
    gpci.pDepthStencilState = &ds;
    gpci.pColorBlendState = &cb;
    gpci.layout = pipe_layout;
    gpci.renderPass = render_pass;

    VkPipeline pipeline = VK_NULL_HANDLE;
    check_vk(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gpci, nullptr, &pipeline), "vkCreateGraphicsPipelines");

    // 5. Generate 3D concrete dam-break flume geometry
    auto flume_meshes = aqua::rendering::generate_dam_break_flume(glm::vec3(4.0f, 1.8f, 1.6f), 0.12f, 0.32f);
    std::vector<aqua::rendering::Vertex> solid_verts;
    std::vector<uint32_t> solid_indices;
    for (const auto& m : flume_meshes) {
        if (m.name == "DamBreakGate") continue; // gate lifted for dam-break release
        const uint32_t base = static_cast<uint32_t>(solid_verts.size());
        const glm::vec3 toned_albedo = m.material.albedo * 0.36f;
        for (auto v : m.vertices) {
            v.color = glm::vec4(toned_albedo, 1.0f);
            solid_verts.push_back(v);
        }
        for (uint32_t ix : m.indices) solid_indices.push_back(base + ix);
    }

    SimpleBuffer solid_vb, solid_ib;
    solid_vb.create(dev, phys, solid_verts.size() * sizeof(aqua::rendering::Vertex),
                    VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    solid_vb.upload(dev, solid_verts.data(), solid_vb.size);
    solid_ib.create(dev, phys, solid_indices.size() * sizeof(uint32_t),
                    VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    solid_ib.upload(dev, solid_indices.data(), solid_ib.size);

    // 6. Initialize SPH simulation & readback buffer
    aqua::ParticleSystem ps(4096);
    const float spacing = 0.10f; // 1000 * 0.10^3 = 1.0 kg (matches SphSolver default particle_mass)
    ps.spawn_block(glm::vec3(-1.85f, 0.06f, -0.66f), glm::vec3(-0.65f, 1.32f, 0.66f), spacing, glm::vec3(0.0f), 1.0f);

    aqua::SimConfig sim_cfg{};
    sim_cfg.smoothing_radius = 0.21f;
    sim_cfg.rest_density = 1000.0f;
    sim_cfg.stiffness = 0.15f;
    sim_cfg.viscosity = 0.03f;
    sim_cfg.gravity = glm::vec3(0.0f, -9.81f, 0.0f);

    aqua::SphSolver solver;
    solver.configure(sim_cfg, aqua::SolverMode::DFSPH);

    aqua::CollisionSystem coll(aqua::AABB{glm::vec3(-1.95f, 0.0f, -0.75f), glm::vec3(1.95f, 1.8f, 0.75f)});

    aqua::SurfaceReconstructor recon;
    aqua::SurfaceReconstructionParams rp{};
    rp.domain_min = glm::vec3(-2.20f, -0.20f, -0.98f);
    rp.domain_max = glm::vec3( 2.20f,  1.65f,  0.98f);
    rp.nx = 72;
    rp.ny = 34;
    rp.nz = 32;
    rp.kernel_radius = 0.165f; // 1.65 * spacing -> hugs actual particle volume, no ballooning
    rp.iso_level = 0.45f;
    rp.smoothing_iterations = 1;

    SimpleBuffer readback;
    readback.create(dev, phys, static_cast<VkDeviceSize>(kWidth) * kHeight * 4,
                    VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    VkCommandBufferAllocateInfo cbai{};
    cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cbai.commandPool = cmd_pool;
    cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbai.commandBufferCount = 1;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    check_vk(vkAllocateCommandBuffers(dev, &cbai, &cmd), "vkAllocateCommandBuffers");

    const glm::vec3 cam_pos(2.6f, 2.3f, 4.4f);
    const glm::vec3 cam_target(0.0f, 0.55f, 0.0f);
    glm::mat4 view = glm::lookAt(cam_pos, cam_target, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 proj = glm::perspective(glm::radians(42.0f), static_cast<float>(kWidth) / kHeight, 0.1f, 50.0f);
    proj[1][1] *= -1.0f; // Vulkan clip-space Y flip
    const glm::mat4 view_proj = proj * view;

    const int num_frames = 16;
    for (int frame = 0; frame < num_frames; ++frame) {
        if (frame > 0) {
            for (int s = 0; s < 12; ++s) {
                solver.step_cpu(ps, coll, 0.004f);
            }
        }
        auto surf = recon.reconstruct(ps.particles(), rp);
        if (surf.empty()) continue;

        SimpleBuffer water_vb, water_ib;
        water_vb.create(dev, phys, surf.vertices.size() * sizeof(aqua::rendering::Vertex),
                        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        water_vb.upload(dev, surf.vertices.data(), water_vb.size);
        water_ib.create(dev, phys, surf.indices.size() * sizeof(uint32_t),
                        VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        water_ib.upload(dev, surf.indices.data(), water_ib.size);

        vkResetCommandBuffer(cmd, 0);
        VkCommandBufferBeginInfo bi{};
        bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        check_vk(vkBeginCommandBuffer(cmd, &bi), "vkBeginCommandBuffer");

        VkClearValue clears[2]{};
        clears[0].color = {{0.10f, 0.115f, 0.135f, 1.0f}};
        clears[1].depthStencil = {1.0f, 0};

        VkRenderPassBeginInfo rpbi{};
        rpbi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rpbi.renderPass = render_pass;
        rpbi.framebuffer = framebuffer;
        rpbi.renderArea = {{0, 0}, {kWidth, kHeight}};
        rpbi.clearValueCount = 2;
        rpbi.pClearValues = clears;
        vkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);

        // Draw concrete dam-break flume
        PushConstants pc{};
        pc.viewProj = view_proj;
        pc.model = glm::mat4(1.0f);
        pc.cameraPosAndIsWater = glm::vec4(cam_pos, 0.0f);
        pc.lightDirAndIntensity = glm::vec4(glm::normalize(glm::vec3(0.55f, 0.90f, 0.45f)), 1.15f);
        vkCmdPushConstants(cmd, pipe_layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(pc), &pc);
        VkDeviceSize zero = 0;
        vkCmdBindVertexBuffers(cmd, 0, 1, &solid_vb.buffer, &zero);
        vkCmdBindIndexBuffer(cmd, solid_ib.buffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cmd, static_cast<uint32_t>(solid_indices.size()), 1, 0, 0, 0);

        // Draw reconstructed 3D Marching Tetrahedra water mesh
        pc.cameraPosAndIsWater = glm::vec4(cam_pos, 1.0f);
        vkCmdPushConstants(cmd, pipe_layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(pc), &pc);
        vkCmdBindVertexBuffers(cmd, 0, 1, &water_vb.buffer, &zero);
        vkCmdBindIndexBuffer(cmd, water_ib.buffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cmd, static_cast<uint32_t>(surf.indices.size()), 1, 0, 0, 0);

        vkCmdEndRenderPass(cmd);

        VkBufferImageCopy region{};
        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        region.imageSubresource.layerCount = 1;
        region.imageExtent = {kWidth, kHeight, 1};
        vkCmdCopyImageToBuffer(cmd, color_img.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.buffer, 1, &region);

        check_vk(vkEndCommandBuffer(cmd), "vkEndCommandBuffer");

        VkSubmitInfo si{};
        si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        si.commandBufferCount = 1;
        si.pCommandBuffers = &cmd;
        check_vk(vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE), "vkQueueSubmit");
        check_vk(vkQueueWaitIdle(queue), "vkQueueWaitIdle");

        void* mapped = nullptr;
        check_vk(vkMapMemory(dev, readback.memory, 0, readback.size, 0, &mapped), "vkMapMemory(readback)");
        char name[64];
        std::snprintf(name, sizeof(name), "/frame_%02d.ppm", frame);
        write_ppm(out_dir + name, static_cast<const uint8_t*>(mapped), kWidth, kHeight);
        vkUnmapMemory(dev, readback.memory);

        std::cout << "[aqua_render] Frame " << frame
                  << ": particles=" << ps.count()
                  << " active_cells=" << surf.active_cells
                  << " verts=" << surf.vertices.size()
                  << " tris=" << surf.triangle_count()
                  << " -> " << (out_dir + name) << "\n";

        water_vb.destroy(dev);
        water_ib.destroy(dev);
    }

    readback.destroy(dev);
    solid_vb.destroy(dev);
    solid_ib.destroy(dev);
    vkDestroyPipeline(dev, pipeline, nullptr);
    vkDestroyPipelineLayout(dev, pipe_layout, nullptr);
    vkDestroyShaderModule(dev, vert_mod, nullptr);
    vkDestroyShaderModule(dev, frag_mod, nullptr);
    vkDestroyFramebuffer(dev, framebuffer, nullptr);
    vkDestroyRenderPass(dev, render_pass, nullptr);
    color_img.destroy(dev);
    depth_img.destroy(dev);
    vkDestroyCommandPool(dev, cmd_pool, nullptr);
    vkDestroyDevice(dev, nullptr);
    vkDestroyInstance(instance, nullptr);
    return 0;
}
