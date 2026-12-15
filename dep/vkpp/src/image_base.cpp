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

#include "vkpp/image_base.hpp"
#include "vkpp/queue.hpp"

namespace vkpp {

std::vector<VkImageMemoryBarrier> image_base::get_dst_memory_barriers(
  const std::vector<VkBufferImageCopy> &regions, 
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask, 
  VkImageLayout old_layout, 
  VkImageLayout new_layout,
  uint32_t src_queue_family, 
  uint32_t dst_queue_family) const 
{
  std::vector<VkImageMemoryBarrier> barriers(regions.size());
  for (uint32_t i = 0; i < regions.size(); ++i) 
  {
    VkImageMemoryBarrier &cur = barriers[i];
    cur.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    cur.image               = m_image;
    cur.oldLayout           = old_layout;
    cur.newLayout           = new_layout;
    cur.srcAccessMask       = src_access_mask;
    cur.dstAccessMask       = dst_access_mask;
    cur.srcQueueFamilyIndex = src_queue_family;
    cur.dstQueueFamilyIndex = dst_queue_family;
    
    VkImageSubresourceRange &range = cur.subresourceRange;
    range.aspectMask        = regions[i].imageSubresource.aspectMask;
    range.baseMipLevel      = regions[i].imageSubresource.mipLevel;
    range.levelCount        = 1;
    range.baseArrayLayer    = regions[i].imageSubresource.baseArrayLayer;
    range.layerCount        = regions[i].imageSubresource.layerCount;
  }
  return barriers;
}

std::vector<VkImageMemoryBarrier> image_base::get_memory_barriers(
  const std::vector<VkImageSubresourceLayers> &regions,
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask, 
  VkImageLayout old_layout,
  VkImageLayout new_layout, 
  uint32_t src_queue_family,
  uint32_t dst_queue_family) const 
{
  std::vector<VkImageMemoryBarrier> barriers(regions.size());
  for (uint32_t i = 0; i < regions.size(); ++i) 
  {
    VkImageMemoryBarrier &cur = barriers[i];
    cur.sType                           = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    cur.image                           = m_image;
    cur.oldLayout                       = old_layout;
    cur.newLayout                       = new_layout;
    cur.srcAccessMask                   = src_access_mask;
    cur.dstAccessMask                   = dst_access_mask;
    cur.srcQueueFamilyIndex             = src_queue_family;
    cur.dstQueueFamilyIndex             = dst_queue_family;
    cur.subresourceRange.aspectMask     = regions[i].aspectMask;
    cur.subresourceRange.baseMipLevel   = regions[i].mipLevel;
    cur.subresourceRange.baseArrayLayer = regions[i].baseArrayLayer;
    cur.subresourceRange.levelCount     = 1;
    cur.subresourceRange.layerCount     = regions[i].layerCount;
  }
  return barriers;
}

std::vector<VkImageMemoryBarrier> image_base::get_memory_barriers(
  const std::vector<VkImageSubresourceRange> &regions,
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask, 
  VkImageLayout old_layout,
  VkImageLayout new_layout, 
  uint32_t src_queue_family,
  uint32_t dst_queue_family) const 
{
  std::vector<VkImageMemoryBarrier> barriers(regions.size());
  for (uint32_t i = 0; i < regions.size(); ++i) 
  {
    VkImageMemoryBarrier &cur = barriers[i];
    cur.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    cur.image               = m_image;
    cur.oldLayout           = old_layout;
    cur.newLayout           = new_layout;
    cur.srcAccessMask       = src_access_mask;
    cur.dstAccessMask       = dst_access_mask;
    cur.srcQueueFamilyIndex = src_queue_family;
    cur.dstQueueFamilyIndex = dst_queue_family;
    cur.subresourceRange    = regions[i];
  }
  return barriers;
}

VkImageMemoryBarrier image_base::get_memory_barrier(
  VkImageAspectFlags aspect_mask, 
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask, 
  VkImageLayout old_layout,
  VkImageLayout new_layout, 
  uint32_t src_queue_family,
  uint32_t dst_queue_family) const 
{
  VkImageMemoryBarrier ret = {};
  ret.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
  ret.image               = m_image;
  ret.oldLayout           = old_layout;
  ret.newLayout           = new_layout;
  ret.srcAccessMask       = src_access_mask;
  ret.dstAccessMask       = dst_access_mask;
  ret.srcQueueFamilyIndex = src_queue_family;
  ret.dstQueueFamilyIndex = dst_queue_family;
  ret.subresourceRange    = get_subresource_range(aspect_mask);
  return ret;
}

VkImageMemoryBarrier image_base::get_dst_memory_barrier(
  const VkBufferImageCopy &region, 
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask, 
  VkImageLayout old_layout,
  VkImageLayout new_layout, 
  uint32_t src_queue_family,
  uint32_t dst_queue_family) const 
{
  VkImageMemoryBarrier ret = {};
  ret.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
  ret.image               = m_image;
  ret.oldLayout           = old_layout;
  ret.newLayout           = new_layout;
  ret.srcAccessMask       = src_access_mask;
  ret.dstAccessMask       = dst_access_mask;
  ret.srcQueueFamilyIndex = src_queue_family;
  ret.dstQueueFamilyIndex = dst_queue_family;
  
  VkImageSubresourceRange &range = ret.subresourceRange;
  range.aspectMask        = region.imageSubresource.aspectMask;
  range.baseMipLevel      = region.imageSubresource.mipLevel;
  range.levelCount        = 1;
  range.baseArrayLayer    = region.imageSubresource.baseArrayLayer;
  range.layerCount        = region.imageSubresource.layerCount;
  return ret;
}

VkImageMemoryBarrier image_base::get_memory_barrier(
  const VkImageSubresourceLayers &region, 
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask, 
  VkImageLayout old_layout,
  VkImageLayout new_layout, 
  uint32_t src_queue_family,
  uint32_t dst_queue_family) const 
{
  VkImageMemoryBarrier ret = {};
  ret.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
  ret.image               = m_image;
  ret.oldLayout           = old_layout;
  ret.newLayout           = new_layout;
  ret.srcAccessMask       = src_access_mask;
  ret.dstAccessMask       = dst_access_mask;
  ret.srcQueueFamilyIndex = src_queue_family;
  ret.dstQueueFamilyIndex = dst_queue_family;
  
  VkImageSubresourceRange &range = ret.subresourceRange;
  range.aspectMask        = region.aspectMask;
  range.baseMipLevel      = region.mipLevel;
  range.levelCount        = 1;
  range.baseArrayLayer    = region.baseArrayLayer;
  range.layerCount        = region.layerCount;
  return ret;
}

VkImageMemoryBarrier image_base::get_memory_barrier(
  const VkImageSubresourceRange &region, 
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask, 
  VkImageLayout old_layout,
  VkImageLayout new_layout, 
  uint32_t src_queue_family,
  uint32_t dst_queue_family) const 
{
  VkImageMemoryBarrier ret = {};
  ret.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
  ret.image               = m_image;
  ret.oldLayout           = old_layout;
  ret.newLayout           = new_layout;
  ret.srcAccessMask       = src_access_mask;
  ret.dstAccessMask       = dst_access_mask;
  ret.srcQueueFamilyIndex = src_queue_family;
  ret.dstQueueFamilyIndex = dst_queue_family;
  ret.subresourceRange    = region;
  return ret;
}

} // namespace vkpp