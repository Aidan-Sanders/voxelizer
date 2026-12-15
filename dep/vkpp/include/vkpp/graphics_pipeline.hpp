/*
 * Copyright (c) 2023-2024 REFUGE STUDIOS PTY LTD. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are not permitted without the express permission of
 * Refuge Studios Pty Ltd.
 *
 * This software and associated documentation files (the "Software") may only
 * be used in connection with products or services provided by
 * Refuge Studios Pty Ltd. Unauthorized use, reproduction, or distribution of
 * this Software, or any portion of it, may result in severe civil and criminal
 * penalties and will be prosecuted to the maximum extent possible under law.
 *
 * THE SOFTWARE IS PROVIDED "AS IS," WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL
 * THE COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY
 * CLAIM, DAMAGES, OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT,
 * OR OTHERWISE, ARISING FROM, OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR
 * THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#ifndef VKPP_GRAPHICS_PIPELINE_HPP
#define VKPP_GRAPHICS_PIPELINE_HPP

#include "pipeline_base.hpp"
#include "render_pass.hpp"
#include <memory>
#include <vector>

namespace vkpp 
{

struct graphics_pipeline_state_t;

class graphics_pipeline : public pipeline_base 
{
private:
  ptr<render_pass> m_render_pass_ptr;

public:
  static ptr<graphics_pipeline> create(
    const ptr<pipeline_layout> &pipeline_layout, 
    const ptr<render_pass> &render_pass,
    const std::vector<VkPipelineShaderStageCreateInfo> &shader_stages,
    const graphics_pipeline_state_t &pipeline_state, 
    uint32_t subpass);
  
  static ptr<graphics_pipeline> create(
    const ptr<pipeline_layout> &pipeline_layout, 
    const ptr<render_pass> &render_pass,
    const VkGraphicsPipelineCreateInfo &create_info);

  VkPipelineBindPoint get_bind_point() const override 
  { 
    return VK_PIPELINE_BIND_POINT_GRAPHICS; 
  }

  const ptr<render_pass> &get_render_pass_ptr() const 
  { 
    return m_render_pass_ptr; 
  }

  ~graphics_pipeline() override = default;
};

struct graphics_pipeline_state_t 
{
  struct rasterization_state_t 
  {
    VkPipelineRasterizationStateCreateInfo m_create_info{
      VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
      nullptr,                         // pNext, can be nullptr if not used
      0,                               // flags, initialize to zero if no specific flags are needed
      VK_FALSE,                        // depthClampEnable
      VK_FALSE,                        // rasterizerDiscardEnable
      VK_POLYGON_MODE_FILL,            // polygonMode (or any other suitable default value)
      VK_CULL_MODE_BACK_BIT,           // cullMode (or any other suitable default value)
      VK_FRONT_FACE_COUNTER_CLOCKWISE, // frontFace (or any other suitable default value)
      VK_FALSE,                        // depthBiasEnable
      0.0f,                            // depthBiasConstantFactor
      0.0f,                            // depthBiasClamp
      0.0f,                            // depthBiasSlopeFactor
      1.0f                             // lineWidth
    };
    void initialize(
      VkPolygonMode polygon_mode, 
      VkFrontFace front_face, 
      VkCullModeFlags cull_mode = VK_CULL_MODE_BACK_BIT);
  } m_rasterization_state{};

  struct vertex_input_state_t 
  {
    std::vector<VkVertexInputBindingDescription> m_bindings;
    std::vector<VkVertexInputAttributeDescription> m_attributes;
    VkPipelineVertexInputStateCreateInfo m_create_info{
      VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
      nullptr, // pNext, can be nullptr if not used
      0,       // flags, initialize to zero if no specific flags are needed
      0,       // vertexBindingDescriptionCount
      nullptr, // pVertexBindingDescriptions
      0,       // vertexAttributeDescriptionCount
      nullptr  // pVertexAttributeDescriptions
    };
    bool m_enable{false};
    void enable(
      const std::vector<VkVertexInputBindingDescription> &bindings, 
      const std::vector<VkVertexInputAttributeDescription> &attributes);
    void enable();
  } m_vertex_input_state{};

  struct input_assembly_state_t 
  {
    VkPipelineInputAssemblyStateCreateInfo m_create_info{
      VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
      nullptr,                             // pNext, can be nullptr if not used
      0,                                   // flags, initialize to zero if no specific flags are needed
      VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, // topology (or any other suitable default value)
      VK_FALSE                             // primitiveRestartEnable
    };
    bool m_enable{false};
    void enable(
      VkPrimitiveTopology topology, 
      VkBool32 primitive_restart_enable = VK_FALSE);
  } m_input_assembly_state{};

  struct tessellation_state_t 
  {
    VkPipelineTessellationStateCreateInfo m_create_info{
      VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO,
      nullptr,   // pNext, can be nullptr if not used
      0,         // flags, initialize to zero if no specific flags are needed
      0          // patchControlPoints
    };
    bool m_enable{false};
    void enable(uint32_t patch_control_points);
  } m_tessellation_state{};

  struct viewport_state_t 
  {
    std::vector<VkViewport> m_viewports;
    std::vector<VkRect2D> m_scissors;
    VkPipelineViewportStateCreateInfo m_create_info{
       VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        nullptr, // pNext, can be nullptr if not used
        0,       // flags, initialize to zero if no specific flags are needed
        0,       // viewportCount
        nullptr, // pViewports
        0,       // scissorCount
        nullptr  // pScissors
    };
    bool m_enable{false};
    void enable(uint32_t viewport_count = 1, uint32_t scissor_count = 1);
    void enable(const std::vector<VkViewport> &viewports, const std::vector<VkRect2D> &scissors);
  } m_viewport_state{};

  struct multisample_state_t 
  {
    VkPipelineMultisampleStateCreateInfo m_create_info{
      VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
      nullptr,               // pNext, can be nullptr if not used
      0,                     // flags, initialize to zero if no specific flags are needed
      VK_SAMPLE_COUNT_1_BIT, // rasterizationSamples
      VK_FALSE,              // sampleShadingEnable
      1.0f,                  // minSampleShading
      nullptr,               // pSampleMask, can be nullptr if not used
      VK_FALSE,              // alphaToCoverageEnable
      VK_FALSE               // alphaToOneEnable
    };
    bool m_enable{false};
    void enable(VkSampleCountFlagBits samples);
  } m_multisample_state{};

  struct depth_stencil_state_t
  {
    VkPipelineDepthStencilStateCreateInfo m_create_info{
      VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
      nullptr,            // pNext, can be nullptr if not used
      0,                  // flags, initialize to zero if no specific flags are needed
      VK_FALSE,           // depthTestEnable
      VK_FALSE,           // depthWriteEnable
      VK_COMPARE_OP_LESS, // depthCompareOp
      VK_FALSE,           // depthBoundsTestEnable
      VK_FALSE,           // stencilTestEnable
      {},                 // front
      {},                 // back
      0.0f,               // minDepthBounds (default value)
      1.0f                // maxDepthBounds (default value)
    };
    bool m_enable{false};
    void enable(
      VkBool32 depth_test_enable = VK_TRUE, 
      VkBool32 depth_write_enable = VK_TRUE, 
      VkCompareOp depth_compare_op = VK_COMPARE_OP_LESS);
  } m_depth_stencil_state{};

  struct color_blend_state_t 
  {
    std::vector<VkPipelineColorBlendAttachmentState> m_color_blend_attachments;
    VkPipelineColorBlendStateCreateInfo m_create_info{
      VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
      nullptr,                 // pNext, can be nullptr if not used
      0,                       // flags, initialize to zero if no specific flags are needed
      VK_FALSE,                // logicOpEnable
      VK_LOGIC_OP_COPY,        // logicOp (or any other suitable default value)
      1,                       // attachmentCount
      nullptr,                 // pAttachments
      {1.0f, 1.0f, 1.0f, 1.0f} // blendConstants
    };
    bool m_enable{false};
    void enable(uint32_t attachment_count, VkBool32 blend_enable);
    void enable(const std::vector<VkPipelineColorBlendAttachmentState> &color_blend_attachments);
  } m_color_blend_state;

  struct dynamic_state_t
  {
    std::vector<VkDynamicState> m_dynamic_states;
    VkPipelineDynamicStateCreateInfo m_create_info{
      VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
      nullptr,        // pNext, can be nullptr if not used
      0,              // flags, initialize to zero if no specific flags are needed
      0,              // dynamicStateCount
      nullptr         // pDynamicStates
    };
    bool m_enable{false};
    void enable(const std::vector<VkDynamicState> &dynamic_states);
  } m_dynamic_state;

  void pop_graphics_pipeline_create_info(VkGraphicsPipelineCreateInfo *info) const;
};

} // namespace vkpp

#endif // VKPP_GRAPHICS_PIPELINE_HPP
