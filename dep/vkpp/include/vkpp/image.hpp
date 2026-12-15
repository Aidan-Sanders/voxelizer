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

#ifndef VKPP_IMAGE_HPP
#define VKPP_IMAGE_HPP

#include "image_base.hpp"
#include "queue.hpp"

namespace vkpp {

class image : public image_base 
{
private:
  ptr<device> m_device_ptr;
  VmaAllocation m_allocation{VK_NULL_HANDLE};

public:
  static ptr<image> create(
    const ptr<device> &device,
    const VkImageCreateInfo &create_info,
    VmaAllocationCreateFlags allocation_flags = 0,
    VmaMemoryUsage memory_usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
    const std::vector<ptr<queue>> &access_queues = {});

  static ptr<image> create_texture_2d(
    const ptr<device> &device, 
    const VkExtent2D &size, 
    uint32_t mip_level,
    VkFormat format, 
    VkImageUsageFlags usage,
    const std::vector<ptr<queue>> &access_queue = {});

  static ptr<image> create_texture_2d_array(
    const ptr<device> &device, 
    const VkExtent2D &size, 
    uint32_t array_layer,
    uint32_t mip_level, 
    VkFormat format, 
    VkImageUsageFlags usage,
    const std::vector<ptr<queue>> &access_queue = {});

  static ptr<image> create_texture_3d(
    const ptr<device> &device, 
    const VkExtent3D &size, 
    uint32_t mip_level,
    VkFormat format, 
    VkImageUsageFlags usage,
    const std::vector<ptr<queue>> &access_queue = {});

  const ptr<device> &get_device_ptr() const override { return m_device_ptr; }

  ~image() override;
};

} // namespace vkpp

#endif // VKPP_IMAGE_HPP
