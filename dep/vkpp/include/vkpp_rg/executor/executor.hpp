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

#pragma once

#ifndef VKPP_RG_DEFAULT_EXECUTOR_HPP
#define VKPP_RG_DEFAULT_EXECUTOR_HPP

#include <vkpp/command_buffer.hpp>
#include <vkpp_rg/interface/object.hpp>
#include <vkpp_rg/interface/pass.hpp>
#include <vkpp_rg/interface/resource.hpp>

namespace vkpp_rg::executor
{

class executor final : public interface::object_base
{
private:
  struct compile_info_t;
  uint8_t m_compile_flags{};
  compile_info_t *m_p_compile_info;

  void compile(const interface::render_graph_base *p_render_graph, const vkpp::ptr<vkpp::queue> &queue);

public:
  explicit executor(interface::parent_t parent);

  ~executor() final;

  void on_event(interface::object_base *p_object, interface::event e);

  void cmd_execute(const interface::render_graph_base *p_render_graph, const vkpp::ptr<vkpp::command_buffer> &command_buffer);

  static const vkpp::ptr<vkpp::image_view> &get_vk_image_view(const interface::managed_image *p_managed_image);

  static const vkpp::ptr<vkpp::image_view> &get_vk_image_view(const interface::combined_image *p_combined_image);

  static const vkpp_rg::interface::buffer_view_t &get_buffer_view(const interface::managed_buffer *p_managed_buffer);

  static const vkpp_rg::interface::buffer_view_t &get_buffer_view(const interface::combined_buffer *p_combined_buffer);

  static void *get_mapped_data(const interface::managed_buffer *p_managed_buffer);

  static void *get_mapped_data(const interface::combined_buffer *p_combined_buffer);

  static uint32_t get_subpass(const interface::pass_base *p_pass);

  const vkpp::ptr<vkpp::render_pass> &get_vk_render_pass(const interface::pass_base *p_pass) const;

  static const vkpp::ptr<vkpp::descriptor_set_layout> &get_vk_descriptor_set_layout(const interface::pass_base *p_pass);

  static const vkpp::ptr<vkpp::descriptor_set> &get_vk_descriptor_set(const interface::pass_base *p_pass);

  static const interface::image_base *get_input_image(const interface::input_base *p_input);

  static const interface::buffer_base *get_input_buffer(const interface::input_base *p_input);

  static const vkpp::ptr<vkpp::pipeline_base> &get_vk_pipeline(const interface::pass_base *p_pass);
};

} // namespace vkpp_rg::executor

#endif // VKPP_RG_DEFAULT_EXECUTOR_HPP