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

#ifndef VKPP_IMAGE_VIEW_HPP
#define VKPP_IMAGE_VIEW_HPP

#include "device_object_base.hpp"
#include "image_base.hpp"
#include "swapchain_image.hpp"
#include "volk.h"
#include <memory>

namespace vkpp 
{

class image_view : public device_object_base 
{
private:
  ptr<image_base> m_image_ptr;
  VkImageSubresourceRange m_subresource_range;
  VkImageView m_image_view{VK_NULL_HANDLE};

public:
  static ptr<image_view> create(
    const ptr<image_base> &image, 
    const VkImageViewCreateInfo &create_info);

  static ptr<image_view> create(
    const ptr<image_base> &image, 
    VkImageViewType view_type, 
    VkFormat format, 
    VkImageAspectFlags aspect_mask, 
    uint32_t base_mip_level = 0, 
    uint32_t level_count = 1,
    uint32_t base_array_layer = 0, 
    uint32_t layer_count = 1,
    const VkComponentMapping &components = {
      VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
      VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY
    }
  );

  static ptr<image_view> create(
    const ptr<image_base> &image, 
    VkImageViewType view_type,
    VkImageAspectFlags aspect_mask = VK_IMAGE_ASPECT_COLOR_BIT);

  static ptr<image_view> create(
    const ptr<image_base> &image, 
    uint32_t mip_level, 
    VkImageViewType view_type,
    VkImageAspectFlags aspect_mask = VK_IMAGE_ASPECT_COLOR_BIT);

#ifdef VKPP_ENABLE_GLFW
  static ptr<image_view> create(const ptr<swapchain_image> &swapchain_image);
#endif

  const ptr<device> &get_device_ptr() const override { return m_image_ptr->get_device_ptr(); }

  const ptr<image_base> &get_image_ptr() const { return m_image_ptr; }

  const VkImageSubresourceRange &get_subresource_range() const { return m_subresource_range; }
  
  VkImageView get_handle() const { return m_image_view; }

  VkImageMemoryBarrier get_memory_barrier(
    VkImageAspectFlags, 
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask, 
    VkImageLayout old_layout,
    VkImageLayout new_layout, 
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const 
  {
    return m_image_ptr->get_memory_barrier(
      m_subresource_range, 
      src_access_mask, 
      dst_access_mask, 
      old_layout,
      new_layout, 
      src_queue_family, 
      dst_queue_family);
  }

  inline VkFramebufferAttachmentImageInfo get_framebuffer_attachment_image_info() const {
    VkFramebufferAttachmentImageInfo ret{m_image_ptr->get_framebuffer_attachment_image_info()};
    ret.layerCount = m_subresource_range.layerCount;
    return ret;
  }

  ~image_view() override;
};

} // namespace vkpp

#endif // VKPP_IMAGE_VIEW_HPP
