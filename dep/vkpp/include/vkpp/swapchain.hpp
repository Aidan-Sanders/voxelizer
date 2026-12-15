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

#ifdef VKPP_ENABLE_GLFW
#ifndef VKPP_SWAPCHAIN_HPP
#define VKPP_SWAPCHAIN_HPP

#include "device_object_base.hpp"
#include "fence.hpp"
#include "queue.hpp"
#include "semaphore.hpp"
#include "surface.hpp"
#include "volk.h"
#include <cinttypes>
#include <memory>
#include <vector>

namespace vkpp {

class swapchain : public device_object_base 
{
private:
  ptr<queue> m_graphics_queue_ptr;
  ptr<present_queue> m_present_queue_ptr;
  VkSwapchainKHR m_swapchain{VK_NULL_HANDLE};
  VkSwapchainCreateInfoKHR m_swapchain_create_info;
  uint32_t m_image_count;

public:
  static ptr<swapchain> create(
    const ptr<queue> &graphics_queue, 
    const ptr<present_queue> &present_queue,
    bool use_vsync, 
    VkImageUsageFlags image_usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);

  static ptr<swapchain> create(const ptr<swapchain> &old_swapchain);

  VkResult acquire_next_image(
    uint32_t *p_image_index, 
    const ptr<semaphore> &signal_semaphore,
    const ptr<fence> &signal_fence) const;

  VkResult present(uint32_t image_index, const semaphore_group &wait_semaphores) const;

  uint32_t get_image_count() const { return m_image_count; }

  VkImageUsageFlags get_image_usage() const { return m_swapchain_create_info.imageUsage; }

  VkSwapchainKHR get_handle() const { return m_swapchain; };

  const ptr<queue> &get_graphics_queue_ptr() const { return m_graphics_queue_ptr; }

  const ptr<present_queue> &get_present_queue_ptr() const { return m_present_queue_ptr; }

  const ptr<device> &get_device_ptr() const override { return m_graphics_queue_ptr->get_device_ptr(); };

  VkFormat get_image_format() const { return m_swapchain_create_info.imageFormat; }

  VkColorSpaceKHR get_image_color_space() const { return m_swapchain_create_info.imageColorSpace; }

  VkExtent2D get_extent() const { return m_swapchain_create_info.imageExtent; }

  ~swapchain() override;
};

} // namespace vkpp

#endif // VKPP_SWAPCHAIN_HPP
#endif // VK_ENABLE_GLFW