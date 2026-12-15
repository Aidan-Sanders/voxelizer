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

#include "vkpp/imageless_framebuffer.hpp"

namespace vkpp {

ptr<imageless_framebuffer>
imageless_framebuffer::create(
  const ptr<render_pass> &render_pass,
  const std::vector<VkFramebufferAttachmentImageInfo> &attachment_image_infos) 
{
  return create(render_pass, attachment_image_infos,
               {attachment_image_infos[0].width, 
                attachment_image_infos[0].height}, 1);
}

ptr<imageless_framebuffer> imageless_framebuffer::create(
  const ptr<vkpp::render_pass> &render_pass,
  const std::vector<ptr<image_view>> &template_image_views) 
{
  uint32_t count = template_image_views.size();
  std::vector<VkFramebufferAttachmentImageInfo> infos(count);
  for (uint32_t i = 0; i < count; ++i)
    infos[i] = template_image_views[i]->get_framebuffer_attachment_image_info();
  return create(render_pass, infos);
}

ptr<imageless_framebuffer> imageless_framebuffer::create(
  const ptr<vkpp::render_pass> &render_pass,
  const std::vector<ptr<image_base>> &template_images) 
{
  uint32_t count = template_images.size();
  std::vector<VkFramebufferAttachmentImageInfo> infos(count);
  for (uint32_t i = 0; i < count; ++i)
    infos[i] = template_images[i]->get_framebuffer_attachment_image_info();	
  return create(render_pass, infos);
}

ptr<imageless_framebuffer>
imageless_framebuffer::create(
  const ptr<render_pass> &render_pass,
  const std::vector<VkFramebufferAttachmentImageInfo> &attachment_image_infos,
  const VkExtent2D &extent, uint32_t layers) 
{
  auto ret = std::make_shared<imageless_framebuffer>();
  ret->m_render_pass_ptr = render_pass;
  ret->m_extent          = extent;
  ret->m_layers          = layers;

  VkFramebufferCreateInfo create_info = {VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
  create_info.flags           = VK_FRAMEBUFFER_CREATE_IMAGELESS_BIT;
  create_info.renderPass      = render_pass->get_handle();
  create_info.attachmentCount = attachment_image_infos.size();
  create_info.pAttachments    = nullptr;
  create_info.width           = extent.width;
  create_info.height          = extent.height;
  create_info.layers          = layers;

  VkFramebufferAttachmentsCreateInfo attachments_info = {VK_STRUCTURE_TYPE_FRAMEBUFFER_ATTACHMENTS_CREATE_INFO};
  attachments_info.attachmentImageInfoCount = attachment_image_infos.size();
  attachments_info.pAttachmentImageInfos = attachment_image_infos.data();

  create_info.pNext = &attachments_info;

  if (vkCreateFramebuffer(render_pass->get_device_ptr()->get_handle(), 
                          &create_info, nullptr, &ret->m_framebuffer) != VK_SUCCESS)
    return nullptr;

  return ret;
}

} // namespace vkpp