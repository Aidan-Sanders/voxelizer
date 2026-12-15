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

#include <vkpp_rg/interface/resource.hpp>
#include <vkpp_rg/interface/render_graph.hpp>

namespace vkpp_rg::interface {

const vkpp::ptr<vkpp::image_view> &combined_image::get_vk_image_view() const 
{
  return executor::executor::get_vk_image_view(this);
}

const vkpp::ptr<vkpp::image_view> &managed_image::get_vk_image_view() const 
{
  return executor::executor::get_vk_image_view(this);
}

const buffer_view_t &managed_buffer::get_buffer_view() const 
{ 
  return executor::executor::get_buffer_view(this); 
}

const buffer_view_t &combined_buffer::get_buffer_view() const 
{ 
  return executor::executor::get_buffer_view(this); 
}

void *combined_buffer::get_mapped_data() const 
{ 
  return executor::executor::get_mapped_data(this); 
}

void *managed_buffer::get_mapped_data() const 
{ 
  return executor::executor::get_mapped_data(this); 
}

} // namespace vkpp_rg::interface