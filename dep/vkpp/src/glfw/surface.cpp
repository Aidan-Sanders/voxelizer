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

#include "vkpp/surface.hpp"

namespace vkpp {

ptr<surface> surface::create(
  const ptr<instance> &instance, 
  GLFWwindow *window) 
{
  auto ret = std::make_shared<surface>();
  ret->m_instance_ptr = instance;
  ret->m_window = window;
  if (glfwCreateWindowSurface(ret->m_instance_ptr->get_handle(), window, nullptr, &ret->m_surface) != VK_SUCCESS)
    return nullptr;
  return ret;
}

surface::~surface() 
{
  if (m_surface)
    vkDestroySurfaceKHR(m_instance_ptr->get_handle(), m_surface, nullptr);
}

} // namespace vkpp