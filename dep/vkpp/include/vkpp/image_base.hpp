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

#ifndef VKPP_IMAGE_BASE_HPP
#define VKPP_IMAGE_BASE_HPP

#include "device_object_base.hpp"
#include "volk.h"

namespace vkpp {
  
class image_base : public device_object_base 
{
private:
  static inline uint32_t simple_ctz(uint32_t x) 
  {
    if (x & 0x80000000u) 
      return 32u;
    
    uint32_t ret{1};
    while (x >> ret) 
      ++ret;
    
    return ret;
  }

protected:
  VkImage m_image{VK_NULL_HANDLE};
  // TODO: VkImageCreateFlags ?
  VkImageUsageFlags m_usage{};
  VkExtent3D m_extent{};
  VkImageType m_type{};
  VkFormat m_format{};
  uint32_t m_mip_levels{};
  uint32_t m_array_layers{};

public:
  ~image_base() override = default;

  VkImage get_handle() const { return m_image; }

  const VkExtent3D &get_extent() const { return m_extent; }
  
  VkExtent2D get_extent_2d() const { return {m_extent.width, m_extent.height}; }

  VkImageUsageFlags get_usage() const { return m_usage; }

  VkImageType get_type() const { return m_type; }

  VkFormat get_format() const { return m_format; }

  uint32_t get_mip_levels() const { return m_mip_levels; }

  uint32_t get_array_layers() const { return m_array_layers; }

  inline static uint32_t query_mip_level(uint32_t w) { return simple_ctz(w); }
  
  inline static uint32_t query_mip_level(const VkExtent2D &size) { 
    return simple_ctz(size.width | size.height); 
  }
  
  inline static uint32_t query_mip_level(const VkExtent3D &size) { 
    return simple_ctz(size.width | size.height | size.depth); 
  }

  VkImageSubresourceRange get_subresource_range(VkImageAspectFlags aspect_mask) const {
    return {aspect_mask, 0, m_mip_levels, 0, m_array_layers};
  }

  std::vector<VkImageMemoryBarrier> get_dst_memory_barriers(
    const std::vector<VkBufferImageCopy> &regions,
    VkAccessFlags src_access_mask, 
    VkAccessFlags dst_access_mask,
    VkImageLayout old_layout, 
    VkImageLayout new_layout,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  std::vector<VkImageMemoryBarrier> get_memory_barriers(
    const std::vector<VkImageSubresourceLayers> &regions,
    VkAccessFlags src_access_mask, 
    VkAccessFlags dst_access_mask,
    VkImageLayout old_layout, 
    VkImageLayout new_layout,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  std::vector<VkImageMemoryBarrier> get_memory_barriers(
    const std::vector<VkImageSubresourceRange> &regions,
    VkAccessFlags src_access_mask, 
    VkAccessFlags dst_access_mask,
    VkImageLayout old_layout, 
    VkImageLayout new_layout,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  VkImageMemoryBarrier get_memory_barrier(
    VkImageAspectFlags aspect_mask, 
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask, 
    VkImageLayout old_layout,
    VkImageLayout new_layout, 
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  VkImageMemoryBarrier get_dst_memory_barrier(
    const VkBufferImageCopy &region, 
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask, 
    VkImageLayout old_layout,
    VkImageLayout new_layout,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  VkImageMemoryBarrier get_memory_barrier(
    const VkImageSubresourceLayers &region, 
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask, 
    VkImageLayout old_layout,
    VkImageLayout new_layout, 
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  VkImageMemoryBarrier get_memory_barrier(
    const VkImageSubresourceRange &region, 
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask, 
    VkImageLayout old_layout,
    VkImageLayout new_layout, 
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  inline VkFramebufferAttachmentImageInfo get_framebuffer_attachment_image_info() const {
    VkFramebufferAttachmentImageInfo ret = {VK_STRUCTURE_TYPE_FRAMEBUFFER_ATTACHMENT_IMAGE_INFO};
		ret.usage = m_usage;
		ret.width = m_extent.width;
		ret.height = m_extent.height;
		ret.layerCount = m_array_layers;
		ret.viewFormatCount = 1;
		ret.pViewFormats = &m_format;
		return ret;
  }
};

} // namespace vkpp

#endif // VKPP_IMAGE_BASE_HPP
