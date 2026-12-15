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

#include "vkpp/swapchain_image.hpp"

namespace vkpp {

std::vector<ptr<swapchain_image>> swapchain_image::create(const ptr<swapchain> &swapchain) 
{
  uint32_t image_count;
  vkGetSwapchainImagesKHR(
    swapchain->get_device_ptr()->get_handle(), 
    swapchain->get_handle(), 
    &image_count, nullptr);
  
  std::vector<VkImage> images(image_count);
  vkGetSwapchainImagesKHR(
    swapchain->get_device_ptr()->get_handle(), 
    swapchain->get_handle(), 
    &image_count, images.data());

  std::vector<ptr<swapchain_image>> ret(image_count);
  for (uint32_t i = 0; i < image_count; ++i) 
  {
    auto ptr = std::make_shared<swapchain_image>();
    ptr->m_swapchain_ptr = swapchain;
    ptr->m_image         = images[i];
    ptr->m_usage         = swapchain->get_image_usage();
    ptr->m_extent        = {swapchain->get_extent().width, swapchain->get_extent().height};
    ptr->m_type          = VK_IMAGE_TYPE_2D;
    ptr->m_format        = swapchain->get_image_format();
    ptr->m_mip_levels    = 1;
    ptr->m_array_layers  = 1;
    ret[i]               = ptr;
  }
  return ret;
}

} // namespace vkpp