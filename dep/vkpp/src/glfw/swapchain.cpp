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

#include "vkpp/swapchain.hpp"
#include <algorithm>

namespace vkpp {

swapchain::~swapchain() 
{
  if (m_swapchain) 
    vkDestroySwapchainKHR(m_graphics_queue_ptr->get_device_ptr()->get_handle(), m_swapchain, nullptr);
}

ptr<swapchain> swapchain::create(
  const ptr<queue> &graphics_queue, 
  const ptr<present_queue> &present_queue,
  bool use_vsync, 
  VkImageUsageFlags image_usage) 
{
  auto ret = std::make_shared<swapchain>();
	ret->m_graphics_queue_ptr = graphics_queue;
	ret->m_present_queue_ptr = present_queue;

	VkPhysicalDevice physical_device = graphics_queue->get_device_ptr()->get_physical_device_ptr()->get_handle();
	VkSurfaceKHR surface = present_queue->get_surface_ptr()->get_handle();

	VkSurfaceCapabilitiesKHR capabilities;
	std::vector<VkSurfaceFormatKHR> surface_formats;
	std::vector<VkPresentModeKHR> present_modes;

	vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device, surface, &capabilities);

	uint32_t format_count;
	vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &format_count, nullptr);
	if (format_count != 0) {
		surface_formats.resize(format_count);
		vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &format_count, surface_formats.data());
	}
	uint32_t present_mode_count;
	vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, surface, &present_mode_count, nullptr);
	if (present_mode_count != 0) {
		present_modes.resize(present_mode_count);
		vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, surface, &present_mode_count, present_modes.data());
	}
	if (surface_formats.empty() || present_modes.empty())
		return nullptr;

	// select surface format
	VkSurfaceFormatKHR surface_format = surface_formats.front();
	if (surface_formats.size() == 1 && surface_formats.front().format == VK_FORMAT_UNDEFINED)
		surface_format.format = VK_FORMAT_B8G8R8A8_UNORM;
	else {
		for (const auto &i : surface_formats)
			if (i.format == VK_FORMAT_B8G8R8A8_UNORM) {
				surface_format = i;
				break;
			}
	}

	// select present mode
	VkPresentModeKHR present_mode = VK_PRESENT_MODE_FIFO_KHR;
	if (!use_vsync) {
		present_mode = VK_PRESENT_MODE_IMMEDIATE_KHR;
		for (const auto &i : present_modes)
			if (i == VK_PRESENT_MODE_MAILBOX_KHR) {
				present_mode = i;
				break;
			}
	}

	// query extent
	VkExtent2D extent = capabilities.currentExtent;
	if (capabilities.currentExtent.width == UINT32_MAX) {
		int width, height;
		glfwGetWindowSize(present_queue->get_surface_ptr()->get_glfw_window(), &width, &height);
		extent = {(uint32_t)width, (uint32_t)height};

		extent.width =
		    std::max(capabilities.minImageExtent.width, std::min(capabilities.maxImageExtent.width, extent.width));
		extent.height =
		    std::max(capabilities.minImageExtent.height, std::min(capabilities.maxImageExtent.height, extent.height));
	}

	// query image count
	uint32_t image_count = capabilities.minImageCount + 1u;
	if (capabilities.maxImageCount > 0 && image_count > capabilities.maxImageCount)
		image_count = capabilities.maxImageCount;

	// create swapchain
	VkSwapchainCreateInfoKHR create_info = {};
	create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	create_info.surface = surface;
	create_info.minImageCount = image_count;
	create_info.imageFormat = surface_format.format;
	create_info.imageColorSpace = surface_format.colorSpace;
	create_info.imageExtent = extent;
	create_info.imageArrayLayers = 1;
	create_info.imageUsage = image_usage;

	if (present_queue->get_family_index() != graphics_queue->get_family_index()) {
		uint32_t queue_family_indices[] = {graphics_queue->get_family_index(), present_queue->get_family_index()};
		create_info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
		create_info.queueFamilyIndexCount = 2;
		create_info.pQueueFamilyIndices = queue_family_indices;
	} else {
		create_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		create_info.queueFamilyIndexCount = 0;
		create_info.pQueueFamilyIndices = nullptr;
	}
	create_info.preTransform = capabilities.currentTransform;
	create_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	create_info.presentMode = present_mode;
	create_info.clipped = VK_TRUE;
	create_info.oldSwapchain = VK_NULL_HANDLE;

	// set constants
	ret->m_swapchain_create_info = create_info;

	if (vkCreateSwapchainKHR(graphics_queue->get_device_ptr()->get_handle(), &create_info, nullptr, &ret->m_swapchain) !=
	    VK_SUCCESS)
		return nullptr;

	// get image count
	vkGetSwapchainImagesKHR(graphics_queue->get_device_ptr()->get_handle(), ret->m_swapchain, &ret->m_image_count,
	                        nullptr);

	return ret;
}

ptr<swapchain> swapchain::create(const ptr<swapchain> &old_swapchain) 
{
  auto ret = std::make_shared<swapchain>();
  ret->m_graphics_queue_ptr    = old_swapchain->m_graphics_queue_ptr;
  ret->m_present_queue_ptr     = old_swapchain->m_present_queue_ptr;
  ret->m_swapchain_create_info = old_swapchain->m_swapchain_create_info;

  VkPhysicalDevice physical_device = old_swapchain->get_device_ptr()->get_physical_device_ptr()->get_handle();

  VkSurfaceCapabilitiesKHR capabilities;
  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
    physical_device, 
    ret->m_present_queue_ptr->get_surface_ptr()->get_handle(),
    &capabilities);

  // query extent
  VkExtent2D extent = capabilities.currentExtent;
  if (capabilities.currentExtent.width == UINT32_MAX) 
  {
    int width, height;
    glfwGetWindowSize(ret->m_present_queue_ptr->get_surface_ptr()->get_glfw_window(), &width, &height);
    extent = {(uint32_t)width, (uint32_t)height};

    extent.width = std::max(capabilities.minImageExtent.width, std::min(capabilities.maxImageExtent.width, extent.width));
    extent.height = std::max(capabilities.minImageExtent.height, std::min(capabilities.maxImageExtent.height, extent.height));
  }

  // create swapchain
  VkSwapchainCreateInfoKHR &create_info = ret->m_swapchain_create_info;
  create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  create_info.imageExtent = extent;
  create_info.oldSwapchain = old_swapchain->get_handle();

  if (vkCreateSwapchainKHR(
    old_swapchain->get_device_ptr()->get_handle(), 
    &create_info, 
    nullptr, 
    &ret->m_swapchain) != VK_SUCCESS)
    return nullptr;

  // get image count
  vkGetSwapchainImagesKHR(
    old_swapchain->get_device_ptr()->get_handle(), 
    ret->m_swapchain, 
    &ret->m_image_count, 
    nullptr);

  return ret;
}

VkResult swapchain::acquire_next_image(
  uint32_t *p_image_index, 
  const ptr<semaphore> &signal_semaphore,
  const ptr<fence> &signal_fence) const 
{
  return vkAcquireNextImageKHR(
    get_device_ptr()->get_handle(), 
    m_swapchain, 
    UINT64_MAX,
    signal_semaphore ? signal_semaphore->get_handle() : VK_NULL_HANDLE,
    signal_fence ? signal_fence->get_handle() : VK_NULL_HANDLE, p_image_index);
}

VkResult swapchain::present(
  uint32_t image_index, 
  const semaphore_group &wait_semaphores) const 
{
  VkPresentInfoKHR present_info = {};
  present_info.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
  present_info.waitSemaphoreCount = wait_semaphores.get_count();
  present_info.pWaitSemaphores    = wait_semaphores.get_semaphores_ptr();
  present_info.swapchainCount     = 1;
  present_info.pSwapchains        = &m_swapchain;
  present_info.pImageIndices      = &image_index;
  present_info.pResults           = nullptr;

  std::lock_guard<std::mutex> lock_guard{m_present_queue_ptr->get_mutex()};
  return vkQueuePresentKHR(m_present_queue_ptr->get_handle(), &present_info);
}

} // namespace vkpp