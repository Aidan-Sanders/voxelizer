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
#ifndef VKPP_SWAPCHAIN_IMAGE_HPP
#define VKPP_SWAPCHAIN_IMAGE_HPP

#include "image_base.hpp"
#include "swapchain.hpp"
#include "volk.h"
#include <memory>
#include <vector>

namespace vkpp {

class swapchain_image : public image_base 
{
private:
  ptr<swapchain> m_swapchain_ptr;

public:
  static std::vector<ptr<swapchain_image>> create(const ptr<swapchain> &swapchain);

  ~swapchain_image() override = default;

  const ptr<device> &get_device_ptr() const override { return m_swapchain_ptr->get_device_ptr(); };

  const ptr<swapchain> &get_swapchain_ptr() const { return m_swapchain_ptr; }
};

} // namespace vkpp

#endif // VKPP_SWAPCHAIN_IMAGE_HPP
#endif // VK_ENABLE_GLFW