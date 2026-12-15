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

#include <vkpp_rg/interface/pass.hpp>
#include <vkpp_rg/interface/render_graph.hpp>

namespace vkpp_rg::interface {

uint32_t graphics_pass_base::get_subpass() const 
{ 
  return executor::executor::get_subpass(this); 
}

const vkpp::ptr<vkpp::render_pass> &graphics_pass_base::get_vk_render_pass() const 
{
  return get_render_graph_ptr()->get_executor()->get_vk_render_pass(this);
}

const vkpp::ptr<vkpp::descriptor_set_layout> &graphics_pass_base::get_vk_descriptor_set_layout() const 
{
  return executor::executor::get_vk_descriptor_set_layout(this);
}

const vkpp::ptr<vkpp::descriptor_set> &graphics_pass_base::get_vk_descriptor_set() const 
{
  return executor::executor::get_vk_descriptor_set(this);
}

const vkpp::ptr<vkpp::descriptor_set_layout> &compute_pass_base::get_vk_descriptor_set_layout() const 
{
  return executor::executor::get_vk_descriptor_set_layout(this);
}

const vkpp::ptr<vkpp::descriptor_set> &compute_pass_base::get_vk_descriptor_set() const 
{
  return executor::executor::get_vk_descriptor_set(this);
}

const image_base *graphics_pass_base::get_input_image(const pool_key &input_key) const 
{
  return executor::executor::get_input_image(get_input(input_key));
}

const buffer_base *graphics_pass_base::get_input_buffer(const pool_key &input_key) const 
{
  return executor::executor::get_input_buffer(get_input(input_key));
}

const image_base *compute_pass_base::get_input_image(const pool_key &input_key) const 
{
  return executor::executor::get_input_image(get_input(input_key));
}

const buffer_base *compute_pass_base::get_input_buffer(const pool_key &input_key) const 
{
  return executor::executor::get_input_buffer(get_input(input_key));
}

const image_base *transfer_pass_base::get_input_image(const pool_key &input_key) const 
{
  return executor::executor::get_input_image(get_input(input_key));
}

const buffer_base *transfer_pass_base::get_input_buffer(const pool_key &input_key) const 
{
  return executor::executor::get_input_buffer(get_input(input_key));
}

const vkpp::ptr<vkpp::pipeline_base> &graphics_pass_base::get_vk_pipeline() const 
{
  return executor::executor::get_vk_pipeline(this);
}

const vkpp::ptr<vkpp::pipeline_base> &compute_pass_base::get_vk_pipeline() const 
{
  return executor::executor::get_vk_pipeline(this);
}

} // namespace vkpp_rg::interface