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

#ifndef VKPP_RG_DEF_EXE_VK_COMMAND_HPP
#define VKPP_RG_DEF_EXE_VK_COMMAND_HPP

#include "../barrier.hpp"
#include "schedule.hpp"
#include "vk_allocation.hpp"

namespace vkpp_rg_executor 
{

class vk_command 
{
public:
  struct pass_cmd_t 
  {
    std::span<const pass_base *const> subpasses; // pointed to subpasses in Schedule::PassGroup
    std::vector<barrier_cmd_t> prior_barriers;

    vkpp::ptr<vkpp::render_pass> vk_render_pass;
    vkpp::ptr<vkpp::imageless_framebuffer> vk_framebuffer;
    std::vector<const image_base *> attachments;
    bool has_clear_values;
  };

private:
  struct args_t 
  {
    const render_graph_base &render_graph;
    const collection &col;
    const dependency &dep;
    const metadata &meta;
    const schedule &timeline; // schedule
    const vk_allocation &allocation;
  };

  class builder;

  std::vector<pass_cmd_t> m_pass_commands;
  std::vector<barrier_cmd_t> m_post_barriers;

public:
  static vk_command create(
    const vkpp::ptr<vkpp::device> &device_ptr, 
    const args_t &args);

  inline const auto &get_pass_commands() const 
  { 
    return m_pass_commands; 
  }

  inline const auto &get_post_barriers() const 
  { 
    return m_post_barriers; 
  }

  static void create_pipeline(const pass_base *p_pass) 
  {
    if (get_pass_info(p_pass).vk_command.update_pipeline) 
    {
      get_pass_info(p_pass).vk_command.update_pipeline = false;
      get_pass_info(p_pass).vk_command.vk_pipeline = p_pass->visit(
        overloaded_t(
          [](pass_with_pipeline auto *p_pipeline_pass) -> vkpp::ptr<vkpp::pipeline_base> 
          {
            return p_pipeline_pass->create_pipeline();
          },
          [](auto &&) -> vkpp::ptr<vkpp::pipeline_base> 
          { 
            return nullptr; 
          }
        )
      );
    }
  }

  static const vkpp::ptr<vkpp::pipeline_base> &get_vk_pipeline(const pass_base *p_pass) 
  {
    return get_pass_info(p_pass).vk_command.vk_pipeline;
  }

  static void update_pipeline(const pass_base *p_pass) 
  { 
    get_pass_info(p_pass).vk_command.update_pipeline = true; 
  }
};

} // namespace vkpp_rg_executor

#endif // VKPP_RG_DEF_EXE_VK_COMMAND_HPP