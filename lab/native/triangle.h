#pragma once
#include "shaders.inc"
#include <stdexcept>
#include <vulkan/vulkan_core.h>
namespace lab {
inline void vkcheck(VkResult r, const char *op) {
  if (r != VK_SUCCESS)
    throw std::runtime_error(std::string(op) + ": " + std::to_string(r));
}
inline VkPipeline makeTriangle(VkDevice device, VkRenderPass pass, VkPipelineLayout layout,
                               uint32_t width, uint32_t height) {
  VkShaderModule shaders[2]{};
  try {
    const uint32_t *codes[] = {tri_vert, tri_frag};
    const size_t sizes[] = {sizeof(tri_vert), sizeof(tri_frag)};
    VkPipelineShaderStageCreateInfo stages[2]{};
    for (int i = 0; i < 2; ++i) {
      VkShaderModuleCreateInfo ci{};
      ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
      ci.codeSize = sizes[i];
      ci.pCode = codes[i];
      vkcheck(vkCreateShaderModule(device, &ci, nullptr, &shaders[i]), "shader");
      stages[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
      stages[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT;
      stages[i].module = shaders[i];
      stages[i].pName = "main";
    }
    VkPipelineVertexInputStateCreateInfo vi{};
    vi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    VkPipelineInputAssemblyStateCreateInfo ia{};
    ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkViewport viewport{0, 0, float(width), float(height), 0, 1};
    VkRect2D scissor{{0, 0}, {width, height}};
    VkPipelineViewportStateCreateInfo vp{};
    vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1;
    vp.pViewports = &viewport;
    vp.scissorCount = 1;
    vp.pScissors = &scissor;
    VkPipelineRasterizationStateCreateInfo rs{};
    rs.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.lineWidth = 1;
    VkPipelineMultisampleStateCreateInfo ms{};
    ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState blend{};
    blend.colorWriteMask = 15;
    VkPipelineColorBlendStateCreateInfo cb{};
    cb.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    cb.attachmentCount = 1;
    cb.pAttachments = &blend;
    VkGraphicsPipelineCreateInfo pc{};
    pc.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pc.stageCount = 2;
    pc.pStages = stages;
    pc.pVertexInputState = &vi;
    pc.pInputAssemblyState = &ia;
    pc.pViewportState = &vp;
    pc.pRasterizationState = &rs;
    pc.pMultisampleState = &ms;
    pc.pColorBlendState = &cb;
    pc.layout = layout;
    pc.renderPass = pass;
    VkPipeline result{};
    vkcheck(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pc, nullptr, &result),
            "pipeline");
    for (auto s : shaders)
      vkDestroyShaderModule(device, s, nullptr);
    return result;
  } catch (...) {
    for (auto s : shaders)
      if (s)
        vkDestroyShaderModule(device, s, nullptr);
    throw;
  }
}
} // namespace lab
