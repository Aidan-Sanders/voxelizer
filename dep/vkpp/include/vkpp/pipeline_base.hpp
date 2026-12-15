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

#ifndef VKPP_PIPELINE_HPP
#define VKPP_PIPELINE_HPP

#include "device_object_base.hpp"
#include "pipeline_layout.hpp"
#include "volk.h"
#include <memory>

namespace vkpp {

class pipeline_base : public device_object_base 
{
protected:
  ptr<pipeline_layout> m_pipeline_layout_ptr;
  VkPipeline m_pipeline{VK_NULL_HANDLE};

public:
  VkPipeline get_handle() const { return m_pipeline; }

  virtual VkPipelineBindPoint get_bind_point() const = 0;

  const ptr<device> &get_device_ptr() const override { return m_pipeline_layout_ptr->get_device_ptr(); }

  const ptr<pipeline_layout> &get_pipeline_layout_ptr() const { return m_pipeline_layout_ptr; }

  ~pipeline_base() override;
};

} // namespace vkpp

#endif // VKPP_PIPELINE_HPP
