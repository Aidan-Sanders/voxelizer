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
#ifndef VKPP_SURFACE_HPP
#define VKPP_SURFACE_HPP

#include "volk.h"
#include <GLFW/glfw3.h>
#include "base.hpp"
#include "instance.hpp"
#include <memory>

namespace vkpp {

class surface : public base 
{
private:
  ptr<instance> m_instance_ptr;
  GLFWwindow *m_window{nullptr};
  VkSurfaceKHR m_surface{VK_NULL_HANDLE};

public:
  static ptr<surface> create(const ptr<instance> &instance, GLFWwindow *window);

  VkSurfaceKHR get_handle() const { return m_surface; }

  GLFWwindow *get_glfw_window() const { return m_window; }

  ~surface() override;
};

} // namespace vkpp

#endif // VKPP_SURFACE_HPP
#endif // VKPP_ENABLE_GLFW