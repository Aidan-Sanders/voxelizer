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

#include "vkpp/graphics_pipeline.hpp"

namespace vkpp {

ptr<graphics_pipeline> graphics_pipeline::create(
  const ptr<pipeline_layout> &pipeline_layout,
  const ptr<render_pass> &render_pass,
  const VkGraphicsPipelineCreateInfo &create_info) 
{
  auto ret = std::make_shared<graphics_pipeline>();
  ret->m_pipeline_layout_ptr = pipeline_layout;
  ret->m_render_pass_ptr     = render_pass;

  VkGraphicsPipelineCreateInfo new_info = create_info;
  new_info.renderPass = render_pass->get_handle();
  new_info.layout     = pipeline_layout->get_handle();
  if (vkCreateGraphicsPipelines(
    pipeline_layout->get_device_ptr()->get_handle(),
    pipeline_layout->get_device_ptr()->get_pipeline_cache_handle(), 
    1, 
    &new_info, 
    nullptr,
    &ret->m_pipeline) != VK_SUCCESS)
    return nullptr;

  return ret;
}

ptr<graphics_pipeline> graphics_pipeline::create(
  const ptr<pipeline_layout> &pipeline_layout,
  const ptr<render_pass> &render_pass,
  const std::vector<VkPipelineShaderStageCreateInfo> &shader_stages,
  const graphics_pipeline_state_t &pipeline_state, 
  uint32_t subpass) 
{
  auto ret = std::make_shared<graphics_pipeline>();
  ret->m_pipeline_layout_ptr = pipeline_layout;
  ret->m_render_pass_ptr     = render_pass;

  VkGraphicsPipelineCreateInfo create_info = {};
  create_info.sType      = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
  create_info.renderPass = render_pass->get_handle();
  create_info.layout     = pipeline_layout->get_handle();
  create_info.stageCount = shader_stages.size();
  create_info.pStages    = shader_stages.data();
  pipeline_state.pop_graphics_pipeline_create_info(&create_info);
  create_info.subpass    = subpass;

  if (vkCreateGraphicsPipelines(
    pipeline_layout->get_device_ptr()->get_handle(),
    pipeline_layout->get_device_ptr()->get_pipeline_cache_handle(), 
    1, 
    &create_info, 
    nullptr,
    &ret->m_pipeline) != VK_SUCCESS)
    return nullptr;
  
  return ret;
}

void graphics_pipeline_state_t::rasterization_state_t::initialize(
  VkPolygonMode polygon_mode, 
  VkFrontFace front_face,
  VkCullModeFlags cull_mode) 
{
  m_create_info.polygonMode = polygon_mode;
  m_create_info.frontFace   = front_face;
  m_create_info.cullMode    = cull_mode;
}

void graphics_pipeline_state_t::vertex_input_state_t::enable(
  const std::vector<VkVertexInputBindingDescription> &bindings,
  const std::vector<VkVertexInputAttributeDescription> &attributes) 
{
  m_enable = true;
  m_bindings = bindings;
  m_attributes = attributes;
  m_create_info.vertexBindingDescriptionCount = m_bindings.size();
  m_create_info.pVertexBindingDescriptions = m_bindings.data();
  m_create_info.vertexAttributeDescriptionCount = m_attributes.size();
  m_create_info.pVertexAttributeDescriptions = m_attributes.data();
}

void graphics_pipeline_state_t::vertex_input_state_t::enable()
{
  m_enable = true;
  m_create_info.vertexBindingDescriptionCount = 0;
  m_create_info.pVertexBindingDescriptions = nullptr;
  m_create_info.vertexAttributeDescriptionCount = 0;
  m_create_info.pVertexAttributeDescriptions = nullptr;
}

void graphics_pipeline_state_t::input_assembly_state_t::enable(
  VkPrimitiveTopology topology,
  VkBool32 primitive_restart_enable) 
{
  m_enable = true;
  m_create_info.topology = topology;
  m_create_info.primitiveRestartEnable = primitive_restart_enable;
}

void graphics_pipeline_state_t::tessellation_state_t::enable(uint32_t patch_control_points) 
{
  m_enable = true;
  m_create_info.patchControlPoints = patch_control_points;
}

void graphics_pipeline_state_t::viewport_state_t::enable(uint32_t viewport_count, uint32_t scissor_count)
{
  m_enable = true;
  m_create_info.viewportCount = viewport_count;
  m_create_info.scissorCount  = scissor_count;
}

void graphics_pipeline_state_t::viewport_state_t::enable(
  const std::vector<VkViewport> &viewports,
  const std::vector<VkRect2D> &scissors) 
{
  m_enable    = true;
  m_viewports = viewports;
  m_scissors  = scissors;
  m_create_info.viewportCount = m_viewports.size();
  m_create_info.pViewports    = m_viewports.data();
  m_create_info.scissorCount  = m_scissors.size();
  m_create_info.pScissors     = m_scissors.data();
}

void graphics_pipeline_state_t::multisample_state_t::enable(VkSampleCountFlagBits samples) 
{
  m_enable = true;
  m_create_info.rasterizationSamples = samples;
}

void graphics_pipeline_state_t::depth_stencil_state_t::enable(
  VkBool32 depth_test_enable, 
  VkBool32 depth_write_enable,
  VkCompareOp depth_compare_op) 
{
  m_enable = true;
  m_create_info.depthTestEnable  = depth_test_enable;
  m_create_info.depthWriteEnable = depth_write_enable;
  m_create_info.depthCompareOp   = depth_compare_op;
}

void graphics_pipeline_state_t::color_blend_state_t::enable(
  uint32_t attachment_count, 
  VkBool32 blend_enable) 
{
  m_enable = true;
  m_color_blend_attachments.resize(attachment_count, {});
  if (blend_enable == VK_TRUE)
    for (auto &i : m_color_blend_attachments) 
    {
      i.blendEnable         = VK_TRUE;
      i.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
      i.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
      i.colorBlendOp        = VK_BLEND_OP_ADD;
      i.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
      i.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
      i.alphaBlendOp        = VK_BLEND_OP_ADD;
      i.colorWriteMask      = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    }
  else
    for (auto &i : m_color_blend_attachments) 
    {
      i.blendEnable    = VK_FALSE;
      i.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT;
    }
  m_create_info.attachmentCount = m_color_blend_attachments.size();
  m_create_info.pAttachments    = m_color_blend_attachments.data();
}

void graphics_pipeline_state_t::color_blend_state_t::enable(
  const std::vector<VkPipelineColorBlendAttachmentState> &color_blend_attachments) 
{
  m_enable = true;
  m_color_blend_attachments     = color_blend_attachments;
  m_create_info.attachmentCount = m_color_blend_attachments.size();
  m_create_info.pAttachments    = m_color_blend_attachments.data();
}

void graphics_pipeline_state_t::dynamic_state_t::enable(
  const std::vector<VkDynamicState> &dynamic_states) 
{
  m_enable = true;
  m_dynamic_states                = dynamic_states;
  m_create_info.dynamicStateCount = m_dynamic_states.size();
  m_create_info.pDynamicStates    = m_dynamic_states.data();
}

void graphics_pipeline_state_t::pop_graphics_pipeline_create_info(
  VkGraphicsPipelineCreateInfo *info) const 
{
  info->pRasterizationState = &m_rasterization_state.m_create_info;
  info->pVertexInputState   = m_vertex_input_state.m_enable ? &m_vertex_input_state.m_create_info : nullptr;
  info->pInputAssemblyState = m_input_assembly_state.m_enable ? &m_input_assembly_state.m_create_info : nullptr;
  info->pTessellationState  = m_tessellation_state.m_enable ? &m_tessellation_state.m_create_info : nullptr;
  info->pViewportState      = m_viewport_state.m_enable ? &m_viewport_state.m_create_info : nullptr;
  info->pMultisampleState   = m_multisample_state.m_enable ? &m_multisample_state.m_create_info : nullptr;
  info->pDepthStencilState  = m_depth_stencil_state.m_enable ? &m_depth_stencil_state.m_create_info : nullptr;
  info->pColorBlendState    = m_color_blend_state.m_enable ? &m_color_blend_state.m_create_info : nullptr;
  info->pDynamicState       = m_dynamic_state.m_enable ? &m_dynamic_state.m_create_info : nullptr;
}

} // namespace vkpp