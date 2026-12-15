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

#include "vkpp/render_pass.hpp"
#include <cassert>

namespace vkpp {

ptr<render_pass> render_pass::create(const ptr<device> &device, const VkRenderPassCreateInfo &create_info) 
{
  auto ret = std::make_shared<render_pass>();
  ret->m_device_ptr = device;
  if (vkCreateRenderPass(device->get_handle(), &create_info, nullptr, &ret->m_render_pass) != VK_SUCCESS)
    return nullptr;

  return ret;
}

ptr<render_pass> render_pass::create(const ptr<device> &device, const VkRenderPassCreateInfo2 &create_info) 
{
  auto ret = std::make_shared<render_pass>();
  ret->m_device_ptr = device;
  if (vkCreateRenderPass2(device->get_handle(), &create_info, nullptr, &ret->m_render_pass) != VK_SUCCESS)
    return nullptr;

  return ret;
}

ptr<render_pass> render_pass::create(const ptr<device> &device, const render_pass_state &state) 
{
  VkRenderPassCreateInfo create_info = {};
  create_info.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
  create_info.pNext           = nullptr;
  create_info.flags           = 0;
  create_info.attachmentCount = 0;
  create_info.pAttachments    = nullptr;
  create_info.subpassCount    = 0;
  create_info.pSubpasses      = nullptr;
  create_info.dependencyCount = 0;
  create_info.pDependencies   = nullptr;
  state.pop_render_pass_create_info(&create_info);
  return create(device, create_info);
}

render_pass::~render_pass() 
{
  if (m_render_pass)
    vkDestroyRenderPass(m_device_ptr->get_handle(), m_render_pass, nullptr);
}

uint32_t render_pass_state::get_subpass(const char *subpass_str) const 
{
  if (!subpass_str) return VK_SUBPASS_EXTERNAL;
  assert(m_subpass_map.find(subpass_str) != m_subpass_map.end());
  return m_subpass_map.at(subpass_str);
}

uint32_t render_pass_state::get_attachment(const char *attachment_str) const 
{
  if (!attachment_str) return VK_ATTACHMENT_UNUSED;
  assert(m_attachment_map.find(attachment_str) != m_attachment_map.end());
  return m_attachment_map.at(attachment_str);
}

void render_pass_state::insert_subpass_dependency(
  uint32_t src_subpass, 
  uint32_t dst_subpass,
  VkPipelineStageFlags src_stage, 
  VkPipelineStageFlags dst_stage,
  VkAccessFlags src_access, 
  VkAccessFlags dst_access,
  VkDependencyFlags dependency_flag) 
{
  subpass_dependency_key_t key = {src_subpass, dst_subpass, dependency_flag};
  auto it = m_subpass_dependency_indices.find(key);
  if (it == m_subpass_dependency_indices.end()) 
  {
    VkSubpassDependency dep = {
      src_subpass, dst_subpass, src_stage, dst_stage,
      src_access,  dst_access,  dependency_flag
    };
    m_subpass_dependency_indices.insert({key, m_subpass_dependencies.size()});
    m_subpass_dependencies.push_back(dep);
  } 
  else 
  {
    VkSubpassDependency &dep = m_subpass_dependencies[it->second];
    dep.srcStageMask |= src_stage;
    dep.dstStageMask |= dst_stage;
    dep.srcAccessMask |= src_access;
    dep.dstAccessMask |= dst_access;
  }
}

void render_pass_state::initialize(uint32_t subpass_count, uint32_t attachment_count) 
{
  m_subpass_infos.resize(subpass_count);
  m_subpass_descriptions.resize(subpass_count);
  for (uint32_t i = 0; i < subpass_count; ++i) 
  {
    // used as flag for register
    m_subpass_descriptions[i].flags = VK_SUBPASS_DESCRIPTION_FLAG_BITS_MAX_ENUM;
    m_subpass_descriptions[i].pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  }

  m_attachment_descriptions.resize(attachment_count);
  for (uint32_t i = 0; i < attachment_count; ++i) 
  {
    // used as flag for register
    m_attachment_descriptions[i].flags = VK_ATTACHMENT_DESCRIPTION_FLAG_BITS_MAX_ENUM;
  }
}

render_pass_state::subpass_attachment_handle render_pass_state::register_subpass(
  uint32_t subpass, const char *subpass_str,
  VkSubpassDescriptionFlags flags) 
{
  assert(subpass < get_subpass_count());
  assert(m_subpass_map.find(subpass_str) == m_subpass_map.end());
  assert(m_subpass_descriptions[subpass].flags == VK_SUBPASS_DESCRIPTION_FLAG_BITS_MAX_ENUM);

  m_subpass_map.insert({subpass_str, subpass});
  m_subpass_descriptions[subpass].flags = flags;
  return {this, subpass};
}

void render_pass_state::register_attachment(
  uint32_t attachment, 
  const char *attachment_str, 
  VkFormat format,
  VkImageLayout initial_layout, 
  VkImageLayout final_layout,
  VkSampleCountFlagBits samples, 
  VkAttachmentLoadOp load_op,
  VkAttachmentStoreOp store_op, 
  VkAttachmentLoadOp stencil_load_op,
  VkAttachmentStoreOp stencil_store_op) 
{
  assert(attachment < get_attachment_count());
  assert(m_attachment_map.find(attachment_str) == m_attachment_map.end());
  assert(m_attachment_descriptions[attachment].flags == VK_ATTACHMENT_DESCRIPTION_FLAG_BITS_MAX_ENUM);

  m_attachment_map.insert({attachment_str, attachment});
  VkAttachmentDescription &des = m_attachment_descriptions[attachment];
  des.flags          = 0; // TODO: attachment description flags ?
  des.format         = format;
  des.initialLayout  = initial_layout;
  des.finalLayout    = final_layout;
  des.samples        = samples;
  des.loadOp         = load_op;
  des.storeOp        = store_op;
  des.stencilLoadOp  = stencil_load_op;
  des.stencilStoreOp = stencil_store_op;
}

void render_pass_state::pop_render_pass_create_info(VkRenderPassCreateInfo *info) const 
{
  info->attachmentCount = m_attachment_descriptions.size();
  info->pAttachments    = info->attachmentCount ? m_attachment_descriptions.data() : nullptr;

  info->subpassCount    = m_subpass_descriptions.size();
  info->pSubpasses      = info->subpassCount ? m_subpass_descriptions.data() : nullptr;

  info->dependencyCount = m_subpass_dependencies.size();
  info->pDependencies   = info->dependencyCount ? m_subpass_dependencies.data() : nullptr;
}

void render_pass_state::add_extra_subpass_dependency(
  const char *src_subpass_str, 
  const char *dst_subpass_str,
  VkPipelineStageFlags src_stage, 
  VkPipelineStageFlags dst_stage,
  VkAccessFlags src_access, 
  VkAccessFlags dst_access,
  VkDependencyFlags dependency_flag) 
{
  insert_subpass_dependency(
    get_subpass(src_subpass_str), get_subpass(dst_subpass_str), src_stage, dst_stage,
    src_access, dst_access, dependency_flag);
}

render_pass_state::subpass_attachment_handle render_pass_state::subpass_attachment_handle::add_color_resolve_attachment(
  const char *attachment_str, 
  VkImageLayout layout, 
  const char *resolve_attachment_str, 
  VkImageLayout resolve_layout,
  const char *generator_subpass_str, 
  VkPipelineStageFlags generator_stage, 
  VkPipelineStageFlags use_stage,
  VkAccessFlags generator_access, 
  VkAccessFlags use_access, 
  VkDependencyFlags dependency_flag) 
{
  auto &info = m_state_ptr->m_subpass_infos[m_subpass];
  info.color_attachment_references.push_back({m_state_ptr->get_attachment(attachment_str), layout});
  info.resolve_attachment_references.push_back({m_state_ptr->get_attachment(resolve_attachment_str), resolve_layout});

  auto &des = m_state_ptr->m_subpass_descriptions[m_subpass];
  des.pColorAttachments    = info.color_attachment_references.data();
  des.colorAttachmentCount = info.color_attachment_references.size();
  des.pResolveAttachments  = info.resolve_attachment_references.data();

  m_state_ptr->insert_subpass_dependency(
    m_state_ptr->get_subpass(generator_subpass_str), m_subpass, generator_stage,
    use_stage, generator_access, use_access, dependency_flag);

  return *this;
}

render_pass_state::subpass_attachment_handle render_pass_state::subpass_attachment_handle::add_input_attachment(
  const char *attachment_str, 
  VkImageLayout layout, const char *generator_subpass_str,
  VkPipelineStageFlags generator_stage, 
  VkPipelineStageFlags use_stage, 
  VkAccessFlags generator_access,
  VkAccessFlags use_access, 
  VkDependencyFlags dependency_flag) 
{
  auto &info = m_state_ptr->m_subpass_infos[m_subpass];
  info.input_attachment_references.push_back({m_state_ptr->get_attachment(attachment_str), layout});

  auto &des = m_state_ptr->m_subpass_descriptions[m_subpass];
  des.pInputAttachments = info.input_attachment_references.data();
  des.inputAttachmentCount = info.input_attachment_references.size();

  m_state_ptr->insert_subpass_dependency(
    m_state_ptr->get_subpass(generator_subpass_str), m_subpass, generator_stage,
    use_stage, generator_access, use_access, dependency_flag);
  
  return *this;
}

render_pass_state::subpass_attachment_handle render_pass_state::subpass_attachment_handle::set_depth_stencil_attachment(
  const char *attachment_str, 
  VkImageLayout layout, const char *src_subpass_str, 
  VkPipelineStageFlags src_stage,
  VkPipelineStageFlags use_stage, 
  VkAccessFlags src_access, 
  VkAccessFlags use_access,
  VkDependencyFlags dependency_flag) 
{
  auto &info = m_state_ptr->m_subpass_infos[m_subpass];
  auto &des = m_state_ptr->m_subpass_descriptions[m_subpass];
  assert(des.pDepthStencilAttachment == nullptr);

  info.depth_stencil_attachment_reference = {m_state_ptr->get_attachment(attachment_str), layout};
  des.pDepthStencilAttachment = &(info.depth_stencil_attachment_reference);

  m_state_ptr->insert_subpass_dependency(
    m_state_ptr->get_subpass(src_subpass_str), m_subpass, src_stage, use_stage,
    src_access, use_access, dependency_flag);
  
  return *this;
}

} // namespace vkpp