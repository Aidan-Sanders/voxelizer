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

#include "vkpp/image_view.hpp"

namespace vkpp {

ptr<image_view> image_view::create(
  const ptr<image_base> &image, 
  VkImageViewType view_type, 
  VkFormat format,
  VkImageAspectFlags aspect_mask, 
  uint32_t base_mip_level, 
  uint32_t level_count,
  uint32_t base_array_layer, 
  uint32_t layer_count,
  const VkComponentMapping &components) 
{
  VkImageViewCreateInfo create_info = {};
  create_info.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  create_info.image                           = image->get_handle();
  create_info.viewType                        = view_type;
  create_info.format                          = format;
  create_info.subresourceRange.aspectMask     = aspect_mask;
  create_info.subresourceRange.baseMipLevel   = base_mip_level;
  create_info.subresourceRange.levelCount     = level_count;
  create_info.subresourceRange.baseArrayLayer = base_array_layer;
  create_info.subresourceRange.layerCount     = layer_count;
  create_info.components                      = components;
  return create(image, create_info);
}

ptr<image_view> image_view::create(
  const ptr<image_base> &image, 
  VkImageViewType view_type,
  VkImageAspectFlags aspect_mask) 
{
  return create(
    image, 
    view_type, 
    image->get_format(), 
    aspect_mask, 
    0, 
    image->get_mip_levels(), 
    0, 
    image->get_array_layers());
}

ptr<image_view> image_view::create(
  const ptr<image_base> &image, 
  uint32_t mip_level, 
  VkImageViewType view_type,
  VkImageAspectFlags aspect_mask) 
{
  return create(
    image, 
    view_type, 
    image->get_format(), 
    aspect_mask, 
    mip_level, 
    1, 0, 
    image->get_array_layers());
}

ptr<image_view> image_view::create(
  const ptr<image_base> &image, 
  const VkImageViewCreateInfo &create_info) 
{
  auto ret = std::make_shared<image_view>();
  ret->m_image_ptr         = image;
  ret->m_subresource_range = create_info.subresourceRange;

  VkImageViewCreateInfo new_info = create_info;
  new_info.image = image->get_handle();
  if (vkCreateImageView(image->get_device_ptr()->get_handle(), &new_info, nullptr, &ret->m_image_view) != VK_SUCCESS)
    return nullptr;

  return ret;
}

image_view::~image_view()
{
  if (m_image_view)
    vkDestroyImageView(m_image_ptr->get_device_ptr()->get_handle(), m_image_view, nullptr);
}

} // namespace vkpp