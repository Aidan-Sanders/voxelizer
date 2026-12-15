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

#ifndef VKPP_PIPELINE_LAYOUT_HPP
#define VKPP_PIPELINE_LAYOUT_HPP

#include "descriptor_set_layout.hpp"
#include "device_object_base.hpp"
#include "volk.h"
#include <memory>
#include <vector>

namespace vkpp {

class pipeline_layout : public device_object_base 
{
private:
  ptr<device> m_device_ptr;
  std::vector<ptr<descriptor_set_layout>> m_descriptor_layout_ptrs;
  VkPipelineLayout m_pipeline_layout{VK_NULL_HANDLE};

public:
  static ptr<pipeline_layout> create(
    const ptr<device> &device,
    const std::vector<ptr<descriptor_set_layout>> &descriptor_layouts,
    const std::vector<VkPushConstantRange> &push_constant_ranges);

  VkPipelineLayout get_handle() const { return m_pipeline_layout; }

  const ptr<device> &get_device_ptr() const override { return m_device_ptr; }

  const std::vector<ptr<descriptor_set_layout>> &get_descriptor_set_ptrs() const { return m_descriptor_layout_ptrs; }

  ~pipeline_layout() override;
};

} // namespace vkpp

#endif // VKPP_PIPELINE_LAYOUT_HPP
