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

#ifndef VKPP_COMPUTE_PIPELINE_HPP
#define VKPP_COMPUTE_PIPELINE_HPP

#include "pipeline_base.hpp"
#include "shader_module.hpp"

namespace vkpp {

// Vulkan Compute Pipeline Wrapper
class compute_pipeline : public pipeline_base 
{
public:
  static ptr<compute_pipeline> create(
    const ptr<pipeline_layout> &pipeline_layout,
    const VkComputePipelineCreateInfo &create_info
  );

  static ptr<compute_pipeline> create(
    const ptr<pipeline_layout> &pipeline_layout,
    const ptr<shader_module> &shader_module);
  
  // deprecated
  static ptr<compute_pipeline> create(
    const ptr<pipeline_layout> &pipeline_layout,
	  const ptr<shader_module> &shader_module,
	  VkSpecializationInfo *p_specialization_info);

  VkPipelineBindPoint get_bind_point() const override { return VK_PIPELINE_BIND_POINT_COMPUTE; }

  ~compute_pipeline() override = default;
};

} // namespace vkpp

#endif // VKPP_COMPUTE_PIPELINE_HPP
