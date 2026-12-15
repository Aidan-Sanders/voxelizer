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

#ifndef VKPP_BUFFER_BASE_HPP
#define VKPP_BUFFER_BASE_HPP

#include "device_object_base.hpp"
#include "volk.h"

namespace vkpp 
{
// Structure representing a subresource range for a buffer
struct buffer_subresource_range_t 
{
  VkDeviceSize offset, size;
};

// Base class for Vulkan buffers
class buffer_base : public device_object_base 
{
protected:
  VkBuffer m_buffer{VK_NULL_HANDLE};
  VkBufferUsageFlags m_usage{};
  VkDeviceSize m_size{0};

public:
  VkBuffer get_handle() const { return m_buffer; }
  
  VkDeviceSize get_size() const { return m_size; }

  VkBufferUsageFlags get_usage() const { return m_usage; }

  ~buffer_base() override = default;

  std::vector<VkBufferMemoryBarrier> get_memory_barriers(
    const std::vector<buffer_subresource_range_t> &regions,
    VkAccessFlags src_access_mask, 
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  // Get source memory barriers for buffer copies
  std::vector<VkBufferMemoryBarrier> get_src_memory_barriers(
    const std::vector<VkBufferCopy> &regions,
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  // Get destination memory barriers for buffer copies
  std::vector<VkBufferMemoryBarrier> get_dst_memory_barriers(
    const std::vector<VkBufferCopy> &regions,
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  // Get source memory barriers for buffer-image copies
  std::vector<VkBufferMemoryBarrier> get_src_memory_barriers(
    const std::vector<VkBufferImageCopy> &regions,
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  // Get a single memory barrier for the entire buffer
  VkBufferMemoryBarrier get_memory_barrier(
    VkAccessFlags src_access_mask, 
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  // Get a memory barrier for a specific buffer subresource range
  VkBufferMemoryBarrier get_memory_barrier(
    const buffer_subresource_range_t &region, 
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  // Get a source memory barrier for a buffer copy region
  VkBufferMemoryBarrier get_src_memory_barrier(
    const VkBufferCopy &region, 
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;

  // Get a destination memory barrier for a buffer copy region
  VkBufferMemoryBarrier get_dst_memory_barrier(
    const VkBufferCopy &region, 
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;
};

} // namespace vkpp

#endif // VKPP_BUFFER_BASE_HPP
