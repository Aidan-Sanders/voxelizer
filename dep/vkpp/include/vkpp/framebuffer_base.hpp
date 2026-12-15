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

#ifndef VKPP_FRAMEBUFFER_BASE_HPP
#define VKPP_FRAMEBUFFER_BASE_HPP

#include "device_object_base.hpp"
#include "render_pass.hpp"
#include "volk.h"

namespace vkpp 
{

class framebuffer_base : public device_object_base 
{
protected:
  ptr<render_pass> m_render_pass_ptr;
  VkFramebuffer m_framebuffer{VK_NULL_HANDLE};
  VkExtent2D m_extent{};
  uint32_t m_layers{};

public:
  VkFramebuffer get_handle() const { return m_framebuffer; }

  const ptr<device> &get_device_ptr() const override 
  { 
    return m_render_pass_ptr->get_device_ptr(); 
  }

  const ptr<render_pass> &get_render_pass_ptr() const 
  { 
    return m_render_pass_ptr; 
  }

  const VkExtent2D &get_extent() const { return m_extent; }

  uint32_t get_layers() const { return m_layers; }

  ~framebuffer_base() override;
};

} // namespace vkpp

#endif // VKPP_FRAMEBUFFER_BASE_HPP
