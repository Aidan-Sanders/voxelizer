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

#include "vkpp/buffer_base.hpp"
#include "vkpp/queue.hpp"

namespace vkpp
{

std::vector<VkBufferMemoryBarrier> buffer_base::get_memory_barriers(
  const std::vector<buffer_subresource_range_t> &regions,
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask,
  uint32_t src_queue_family,
  uint32_t dst_queue_family) const
{
  std::vector<VkBufferMemoryBarrier> barriers(regions.size());
  for (uint32_t i = 0; i < regions.size(); ++i)
  {
    VkBufferMemoryBarrier &cur = barriers[i];
    cur.sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    cur.size                = regions[i].size;
    cur.buffer              = m_buffer;
    cur.offset              = regions[i].offset;
    cur.srcAccessMask       = src_access_mask;
    cur.dstAccessMask       = dst_access_mask;
    cur.srcQueueFamilyIndex = src_queue_family;
    cur.dstQueueFamilyIndex = dst_queue_family;
  }
  return barriers;
}

std::vector<VkBufferMemoryBarrier> buffer_base::get_src_memory_barriers(
  const std::vector<VkBufferCopy> &regions,
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask,
  uint32_t src_queue_family,
  uint32_t dst_queue_family) const
{
  std::vector<VkBufferMemoryBarrier> barriers(regions.size());
  for (uint32_t i = 0; i < regions.size(); ++i)
  {
    VkBufferMemoryBarrier &cur = barriers[i];
    cur.sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    cur.size                = regions[i].size;
    cur.buffer              = m_buffer;
    cur.offset              = regions[i].srcOffset;
    cur.srcAccessMask       = src_access_mask;
    cur.dstAccessMask       = dst_access_mask;
    cur.srcQueueFamilyIndex = src_queue_family;
    cur.dstQueueFamilyIndex = dst_queue_family;
  }
  return barriers;
}

std::vector<VkBufferMemoryBarrier> buffer_base::get_dst_memory_barriers(
  const std::vector<VkBufferCopy> &regions,
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask,
  uint32_t src_queue_family,
  uint32_t dst_queue_family) const
{
  std::vector<VkBufferMemoryBarrier> barriers(regions.size());
  for (uint32_t i = 0; i < regions.size(); ++i)
  {
    VkBufferMemoryBarrier &cur = barriers[i];
    cur.sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    cur.size                = regions[i].size;
    cur.buffer              = m_buffer;
    cur.offset              = regions[i].dstOffset;
    cur.srcAccessMask       = src_access_mask;
    cur.dstAccessMask       = dst_access_mask;
    cur.srcQueueFamilyIndex = src_queue_family;
    cur.dstQueueFamilyIndex = dst_queue_family;
  }
  return barriers;
}

std::vector<VkBufferMemoryBarrier> buffer_base::get_src_memory_barriers(
  const std::vector<VkBufferImageCopy> &regions,
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask,
  uint32_t src_queue_family,
  uint32_t dst_queue_family) const
{
  std::vector<VkBufferMemoryBarrier> barriers(regions.size());
  for (uint32_t i = 0; i < regions.size(); i++)
  {
    VkBufferMemoryBarrier &cur = barriers[i];
    cur.sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    cur.size                = (i == regions.size() - 1) ? m_size - regions[i].bufferOffset : regions[i + 1].bufferOffset - regions[i].bufferOffset;
    cur.buffer              = m_buffer;
    cur.offset              = regions[i].bufferOffset;
    cur.srcAccessMask       = src_access_mask;
    cur.dstAccessMask       = dst_access_mask;
    cur.srcQueueFamilyIndex = src_queue_family;
    cur.dstQueueFamilyIndex = dst_queue_family;
  }
  return barriers;
}

VkBufferMemoryBarrier buffer_base::get_memory_barrier(
  const buffer_subresource_range_t &region, 
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask, 
  uint32_t src_queue_family,
  uint32_t dst_queue_family) const
{
  VkBufferMemoryBarrier ret = {};
  ret.sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
  ret.size                = region.size;
  ret.buffer              = m_buffer;
  ret.offset              = region.offset;
  ret.srcAccessMask       = src_access_mask;
  ret.dstAccessMask       = dst_access_mask;
  ret.srcQueueFamilyIndex = src_queue_family;
  ret.dstQueueFamilyIndex = dst_queue_family;
  return ret;
}

VkBufferMemoryBarrier buffer_base::get_src_memory_barrier(
  const VkBufferCopy &region, 
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask, 
  uint32_t src_queue_family,
  uint32_t dst_queue_family) const
{
  VkBufferMemoryBarrier ret = {};
  ret.sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
  ret.size                = region.size;
  ret.buffer              = m_buffer;
  ret.offset              = region.srcOffset;
  ret.srcAccessMask       = src_access_mask;
  ret.dstAccessMask       = dst_access_mask;
  ret.srcQueueFamilyIndex = src_queue_family;
  ret.dstQueueFamilyIndex = dst_queue_family;
  return ret;
}

VkBufferMemoryBarrier buffer_base::get_dst_memory_barrier(
  const VkBufferCopy &region, 
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask, 
  uint32_t src_queue_family,
  uint32_t dst_queue_family) const
{
  VkBufferMemoryBarrier ret = {};
  ret.sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
  ret.size                = region.size;
  ret.buffer              = m_buffer;
  ret.offset              = region.dstOffset;
  ret.srcAccessMask       = src_access_mask;
  ret.dstAccessMask       = dst_access_mask;
  ret.srcQueueFamilyIndex = src_queue_family;
  ret.dstQueueFamilyIndex = dst_queue_family;
  return ret;
}

VkBufferMemoryBarrier buffer_base::get_memory_barrier(
  VkAccessFlags src_access_mask, 
  VkAccessFlags dst_access_mask,
  uint32_t src_queue_family, 
  uint32_t dst_queue_family) const
{
  VkBufferMemoryBarrier ret = {};
  ret.sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
  ret.size                = m_size;
  ret.buffer              = m_buffer;
  ret.offset              = 0;
  ret.srcAccessMask       = src_access_mask;
  ret.dstAccessMask       = dst_access_mask;
  ret.srcQueueFamilyIndex = src_queue_family;
  ret.dstQueueFamilyIndex = dst_queue_family;
  return ret;
}

} // namespace vkpp