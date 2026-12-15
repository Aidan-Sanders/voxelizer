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

#include "vkpp/framebuffer.hpp"

namespace vkpp {

ptr<framebuffer> framebuffer::create(
  const ptr<render_pass> &render_pass, 
  const std::vector<ptr<image_view>> &image_views,
  const VkExtent2D &extent, 
  uint32_t layers) 
{
  auto ret = std::make_shared<framebuffer>();
  ret->m_render_pass_ptr = render_pass;
  ret->m_image_view_ptrs = image_views;
  ret->m_extent          = extent;
  ret->m_layers          = layers;

  std::vector<VkImageView> attachments(image_views.size());
  for (uint32_t i = 0; i < image_views.size(); ++i)
    attachments[i] = image_views[i]->get_handle();

  VkFramebufferCreateInfo create_info = {};
  create_info.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
  create_info.renderPass      = render_pass->get_handle();
  create_info.attachmentCount = attachments.size();
  create_info.pAttachments    = attachments.data();
  create_info.width           = extent.width;
  create_info.height          = extent.height;
  create_info.layers          = layers;
  if (vkCreateFramebuffer(
    render_pass->get_device_ptr()->get_handle(), 
    &create_info, 
    nullptr, 
    &ret->m_framebuffer) != VK_SUCCESS)
    return nullptr;

  return ret;
}

ptr<framebuffer> framebuffer::create(
  const ptr<render_pass> &render_pass, 
  const ptr<image_view> &image_view) 
{
  return create(render_pass, {image_view}, image_view->get_image_ptr()->get_extent_2d(), 1);
}

} // namespace vkpp