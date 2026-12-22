#include "vulkan_viewport.h"

#include <QFile>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QMutexLocker>
#include "../import/model_loader.h"
#include <algorithm>
#include <cstring>
#include <iterator>

#include <array>
#include <cstdint>

#ifndef NOVA_SHADER_DIR
#define NOVA_SHADER_DIR "shaders"
#endif

namespace {
struct PushConstants { float camera[4]; float pan[2]; float padding[2]; float material[4]; };

VkShaderModule loadShader(VkDevice device, const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return VK_NULL_HANDLE;

    const QByteArray bytes = file.readAll();
    if (bytes.isEmpty() || (bytes.size() % 4) != 0)
        return VK_NULL_HANDLE;

    VkShaderModuleCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = static_cast<size_t>(bytes.size());
    info.pCode = reinterpret_cast<const uint32_t *>(bytes.constData());

    VkShaderModule module = VK_NULL_HANDLE;
    if (vkCreateShaderModule(device, &info, nullptr, &module) != VK_SUCCESS)
        return VK_NULL_HANDLE;
    return module;
}
}


void VulkanViewport::setMaterial(float metallic, float roughness) noexcept
{
    m_metallic = qBound(0.0f, metallic, 1.0f);
    m_roughness = qBound(0.04f, roughness, 1.0f);
    requestUpdate();
}

void VulkanViewport::setModel(const nova::import::ModelData& model)
{
    if (model.vertices.empty() || model.indices.empty()) return;
    float lo[3], hi[3];
    for (int a=0; a<3; ++a) lo[a]=hi[a]=model.vertices.front().position[a];
    for (const auto& v : model.vertices) for (int a=0; a<3; ++a) {
        lo[a]=std::min(lo[a],v.position[a]); hi[a]=std::max(hi[a],v.position[a]);
    }
    const float center[3]={(lo[0]+hi[0])*0.5f,(lo[1]+hi[1])*0.5f,(lo[2]+hi[2])*0.5f};
    const float extent=std::max({hi[0]-lo[0],hi[1]-lo[1],hi[2]-lo[2]});
    const float scale=extent>1.0e-6f?2.0f/extent:1.0f;
    std::vector<float> packed;
    packed.reserve(model.vertices.size()*8);
    for (const auto& v : model.vertices) {
        packed.push_back((v.position[0]-center[0])*scale);
        packed.push_back((v.position[1]-center[1])*scale);
        packed.push_back((v.position[2]-center[2])*scale);
        packed.insert(packed.end(),std::begin(v.normal),std::end(v.normal));
        packed.insert(packed.end(),std::begin(v.uv),std::end(v.uv));
    }
    {
        QMutexLocker lock(&m_modelMutex);
        m_vertices=std::move(packed); m_indices=model.indices; ++m_modelRevision;
    }
    requestUpdate();
}

bool VulkanViewport::copyModel(std::vector<float>& vertices,std::vector<std::uint32_t>& indices,
                               std::uint64_t& revision) const
{
    QMutexLocker lock(&m_modelMutex);
    vertices=m_vertices; indices=m_indices; revision=m_modelRevision;
    return !vertices.empty() && !indices.empty();
}

VulkanViewport::VulkanViewport()
{
    setPreferredColorFormats({VK_FORMAT_B8G8R8A8_UNORM,
                              VK_FORMAT_R8G8B8A8_UNORM});

    // Keep a visible startup object until the user imports a mesh.
    nova::import::ModelData cube;
    const float positions[6][4][3] = {
        {{-1,-1, 1},{ 1,-1, 1},{ 1, 1, 1},{-1, 1, 1}},
        {{ 1,-1,-1},{-1,-1,-1},{-1, 1,-1},{ 1, 1,-1}},
        {{-1,-1,-1},{-1,-1, 1},{-1, 1, 1},{-1, 1,-1}},
        {{ 1,-1, 1},{ 1,-1,-1},{ 1, 1,-1},{ 1, 1, 1}},
        {{-1, 1, 1},{ 1, 1, 1},{ 1, 1,-1},{-1, 1,-1}},
        {{-1,-1,-1},{ 1,-1,-1},{ 1,-1, 1},{-1,-1, 1}}
    };
    const float normals[6][3] = {
        {0,0,1},{0,0,-1},{-1,0,0},{1,0,0},{0,1,0},{0,-1,0}
    };
    for (int face=0; face<6; ++face) {
        const std::uint32_t base=static_cast<std::uint32_t>(cube.vertices.size());
        for (int corner=0; corner<4; ++corner) {
            nova::import::ModelVertex v{};
            for (int axis=0; axis<3; ++axis) {
                v.position[axis]=positions[face][corner][axis];
                v.normal[axis]=normals[face][axis];
            }
            v.uv[0]=(corner==1 || corner==2)?1.0f:0.0f;
            v.uv[1]=(corner>=2)?1.0f:0.0f;
            cube.vertices.push_back(v);
        }
        cube.indices.insert(cube.indices.end(),{base,base+1,base+2,base,base+2,base+3});
    }
    setModel(cube);
}

QVulkanWindowRenderer *VulkanViewport::createRenderer()
{
    return new VulkanViewportRenderer(this);
}

void VulkanViewport::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton || event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        m_dragging = true;
        m_lastMouse = event->position().toPoint();
        event->accept();
        return;
    }
    QVulkanWindow::mousePressEvent(event);
}

void VulkanViewport::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging && event->buttons() != Qt::NoButton) {
        const QPoint current = event->position().toPoint();
        const QPoint delta = current - m_lastMouse;
        m_lastMouse = current;
        if (event->buttons() & Qt::RightButton) {
            m_panX += float(delta.x()) * 0.003f / m_zoom;
            m_panY -= float(delta.y()) * 0.003f / m_zoom;
        } else {
            m_yaw += float(delta.x()) * 0.008f;
            m_pitch = qBound(-1.45f, m_pitch + float(delta.y()) * 0.008f, 1.45f);
        }
        requestUpdate();
        event->accept();
        return;
    }
    m_dragging = false;
    QVulkanWindow::mouseMoveEvent(event);
}

void VulkanViewport::wheelEvent(QWheelEvent *event)
{
    const float steps = float(event->angleDelta().y()) / 120.0f;
    m_zoom = qBound(0.35f, m_zoom * (1.0f + steps * 0.12f), 3.5f);
    requestUpdate();
    event->accept();
}

VulkanViewportRenderer::VulkanViewportRenderer(VulkanViewport *window)
    : m_window(window)
{
}

VulkanViewportRenderer::~VulkanViewportRenderer()
{
    destroyPipeline();
}

void VulkanViewportRenderer::initResources()
{
}

void VulkanViewportRenderer::initSwapChainResources()
{
    // The default render pass is valid once the swapchain has been created.
    createPipeline();
}

void VulkanViewportRenderer::releaseSwapChainResources()
{
    destroyPipeline();
}

void VulkanViewportRenderer::releaseResources()
{
    destroyPipeline();
    destroyBuffer(m_vertexBuffer,m_vertexMemory);
    destroyBuffer(m_indexBuffer,m_indexMemory);
    m_uploadedRevision = 0;
}

bool VulkanViewportRenderer::createPipeline()
{
    const VkDevice device = m_window->device();
    const VkShaderModule vertex = loadShader(
        device, QStringLiteral(NOVA_SHADER_DIR "/viewport.vert.spv"));
    const VkShaderModule fragment = loadShader(
        device, QStringLiteral(NOVA_SHADER_DIR "/viewport.frag.spv"));

    if (vertex == VK_NULL_HANDLE || fragment == VK_NULL_HANDLE) {
        if (vertex != VK_NULL_HANDLE)
            vkDestroyShaderModule(device, vertex, nullptr);
        if (fragment != VK_NULL_HANDLE)
            vkDestroyShaderModule(device, fragment, nullptr);
        return false;
    }

    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushRange.offset = 0;
    pushRange.size = sizeof(PushConstants);

    VkPipelineLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &pushRange;

    if (vkCreatePipelineLayout(device, &layoutInfo, nullptr, &m_pipelineLayout) != VK_SUCCESS) {
        vkDestroyShaderModule(device, vertex, nullptr);
        vkDestroyShaderModule(device, fragment, nullptr);
        return false;
    }

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vertex;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fragment;
    stages[1].pName = "main";


    VkVertexInputBindingDescription binding{0, sizeof(float)*8, VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attrs[3]{
        {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},
        {1,0,VK_FORMAT_R32G32B32_SFLOAT,sizeof(float)*3},
        {2,0,VK_FORMAT_R32G32_SFLOAT,sizeof(float)*6}};
    VkPipelineVertexInputStateCreateInfo vertexInput{};
    vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInput.vertexBindingDescriptionCount=1;
    vertexInput.pVertexBindingDescriptions=&binding;
    vertexInput.vertexAttributeDescriptionCount=3;
    vertexInput.pVertexAttributeDescriptions=attrs;

    VkPipelineInputAssemblyStateCreateInfo assembly{};
    assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewport{};
    viewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport.viewportCount = 1;
    viewport.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo raster{};
    raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode = VK_CULL_MODE_NONE;
    raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    raster.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisample{};
    multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depth{};
    depth.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depth.depthTestEnable = VK_TRUE;
    depth.depthWriteEnable = VK_TRUE;
    depth.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;

    VkPipelineColorBlendAttachmentState blendAttachment{};
    blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
                                     VK_COLOR_COMPONENT_G_BIT |
                                     VK_COLOR_COMPONENT_B_BIT |
                                     VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo blend{};
    blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    blend.attachmentCount = 1;
    blend.pAttachments = &blendAttachment;

    const VkDynamicState dynamicStates[] = {
        VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR
    };
    VkPipelineDynamicStateCreateInfo dynamic{};
    dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic.dynamicStateCount = 2;
    dynamic.pDynamicStates = dynamicStates;

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = stages;
    pipelineInfo.pVertexInputState = &vertexInput;
    pipelineInfo.pInputAssemblyState = &assembly;
    pipelineInfo.pViewportState = &viewport;
    pipelineInfo.pRasterizationState = &raster;
    pipelineInfo.pMultisampleState = &multisample;
    pipelineInfo.pDepthStencilState = &depth;
    pipelineInfo.pColorBlendState = &blend;
    pipelineInfo.pDynamicState = &dynamic;
    pipelineInfo.layout = m_pipelineLayout;
    pipelineInfo.renderPass = m_window->defaultRenderPass();
    pipelineInfo.subpass = 0;

    const VkResult result = vkCreateGraphicsPipelines(
        device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &m_pipeline);

    vkDestroyShaderModule(device, vertex, nullptr);
    vkDestroyShaderModule(device, fragment, nullptr);

    if (result != VK_SUCCESS) {
        destroyPipeline();
        return false;
    }
    return true;
}


bool VulkanViewportRenderer::createBuffer(VkBufferUsageFlags usage,VkDeviceSize size,
                                          VkBuffer& buffer,VkDeviceMemory& memory)
{
    if (!size) return false;
    VkBufferCreateInfo ci{}; ci.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    ci.size=size; ci.usage=usage; ci.sharingMode=VK_SHARING_MODE_EXCLUSIVE;
    const VkDevice d=m_window->device();
    if (vkCreateBuffer(d,&ci,nullptr,&buffer)!=VK_SUCCESS) return false;
    VkMemoryRequirements req{}; vkGetBufferMemoryRequirements(d,buffer,&req);
    VkMemoryAllocateInfo ai{}; ai.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    ai.allocationSize=req.size; ai.memoryTypeIndex=m_window->hostVisibleMemoryIndex();
    if (vkAllocateMemory(d,&ai,nullptr,&memory)!=VK_SUCCESS) {
        vkDestroyBuffer(d,buffer,nullptr); buffer=VK_NULL_HANDLE; return false;
    }
    if (vkBindBufferMemory(d,buffer,memory,0)!=VK_SUCCESS) {
        vkFreeMemory(d,memory,nullptr); vkDestroyBuffer(d,buffer,nullptr);
        memory=VK_NULL_HANDLE; buffer=VK_NULL_HANDLE; return false;
    }
    return true;
}

void VulkanViewportRenderer::destroyBuffer(VkBuffer& buffer,VkDeviceMemory& memory)
{
    if (!m_window || !m_window->device()) return;
    const VkDevice d=m_window->device();
    if (buffer) vkDestroyBuffer(d,buffer,nullptr);
    if (memory) vkFreeMemory(d,memory,nullptr);
    buffer=VK_NULL_HANDLE; memory=VK_NULL_HANDLE;
}

void VulkanViewportRenderer::updateModelBuffers()
{
    std::vector<float> vertices; std::vector<std::uint32_t> indices; std::uint64_t revision=0;
    if (!m_window->copyModel(vertices,indices,revision) || revision==m_uploadedRevision) return;
    vkDeviceWaitIdle(m_window->device());
    destroyBuffer(m_vertexBuffer,m_vertexMemory); destroyBuffer(m_indexBuffer,m_indexMemory);
    m_indexCount=0;
    const VkDeviceSize vb=vertices.size()*sizeof(float), ib=indices.size()*sizeof(std::uint32_t);
    if (!createBuffer(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,vb,m_vertexBuffer,m_vertexMemory) ||
        !createBuffer(VK_BUFFER_USAGE_INDEX_BUFFER_BIT,ib,m_indexBuffer,m_indexMemory)) {
        destroyBuffer(m_vertexBuffer,m_vertexMemory); destroyBuffer(m_indexBuffer,m_indexMemory); return;
    }
    void* p=nullptr;
    if (vkMapMemory(m_window->device(),m_vertexMemory,0,vb,0,&p)!=VK_SUCCESS) return;
    std::memcpy(p,vertices.data(),static_cast<size_t>(vb));
    vkUnmapMemory(m_window->device(),m_vertexMemory);
    if (vkMapMemory(m_window->device(),m_indexMemory,0,ib,0,&p)!=VK_SUCCESS) return;
    std::memcpy(p,indices.data(),static_cast<size_t>(ib));
    vkUnmapMemory(m_window->device(),m_indexMemory);
    m_indexCount=static_cast<std::uint32_t>(indices.size()); m_uploadedRevision=revision;
}

void VulkanViewportRenderer::destroyPipeline()
{
    if (!m_window || !m_window->device())
        return;

    const VkDevice device = m_window->device();
    if (m_pipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(device, m_pipeline, nullptr);
        m_pipeline = VK_NULL_HANDLE;
    }
    if (m_pipelineLayout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(device, m_pipelineLayout, nullptr);
        m_pipelineLayout = VK_NULL_HANDLE;
    }
}

void VulkanViewportRenderer::startNextFrame()
{
    updateModelBuffers();
    const QSize size = m_window->swapChainImageSize();
    VkClearValue clearValues[2]{};
    clearValues[0].color.float32[0] = 0.075f;
    clearValues[0].color.float32[1] = 0.090f;
    clearValues[0].color.float32[2] = 0.115f;
    clearValues[0].color.float32[3] = 1.0f;
    clearValues[1].depthStencil.depth = 1.0f;

    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = m_window->defaultRenderPass();
    renderPassInfo.framebuffer = m_window->currentFramebuffer();
    renderPassInfo.renderArea.extent = {
        static_cast<uint32_t>(size.width()),
        static_cast<uint32_t>(size.height())};
    renderPassInfo.clearValueCount = 2;
    renderPassInfo.pClearValues = clearValues;

    VkCommandBuffer commandBuffer = m_window->currentCommandBuffer();
    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

    if (m_pipeline != VK_NULL_HANDLE && size.width() > 0 && size.height() > 0) {
        VkViewport viewport{};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = static_cast<float>(size.width());
        viewport.height = static_cast<float>(size.height());
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;

        VkRect2D scissor{};
        scissor.extent = {static_cast<uint32_t>(size.width()),
                          static_cast<uint32_t>(size.height())};

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline);

        const float aspect = float(size.width()) / float(size.height());
        const PushConstants constants{{m_window->yaw(), m_window->pitch(), m_window->zoom(), aspect},
                                      {m_window->panX(),m_window->panY()},{0.0f,0.0f},
                                      {m_window->metallic(),m_window->roughness(),0.0f,0.0f}};
        vkCmdPushConstants(commandBuffer, m_pipelineLayout,
                           VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                           sizeof(PushConstants), &constants);
        if (m_vertexBuffer && m_indexBuffer && m_indexCount) {
            const VkDeviceSize offset=0;
            vkCmdBindVertexBuffers(commandBuffer,0,1,&m_vertexBuffer,&offset);
            vkCmdBindIndexBuffer(commandBuffer,m_indexBuffer,0,VK_INDEX_TYPE_UINT32);
            vkCmdDrawIndexed(commandBuffer,m_indexCount,1,0,0,0);
        }
    }

    vkCmdEndRenderPass(commandBuffer);
    m_window->frameReady();
    m_window->requestUpdate();
}
