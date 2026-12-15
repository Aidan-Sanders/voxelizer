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

#ifndef VKPP_VK_RUNNER_HPP
#define VKPP_VK_RUNNER_HPP

#include "vk_command.hpp"
#include "vk_descriptor.hpp"

#include <span>

namespace vkpp_rg_executor 
{

class vk_runner 
{
private:
  struct args_t 
  {
    const render_graph_base &render_graph;
    const collection &col;
    const dependency &dep;
    const metadata &meta;
    const schedule &timeline;
    const vk_allocation &allocation;
    const vk_command &command;
    const vk_descriptor &descriptor;
  };

  static auto &get_runner_cache(const resource_base *p_resource) 
  { 
    return get_resource_info(p_resource).vk_runner; 
  }

  static void cmd_pipeline_barriers(
    const vkpp::ptr<vkpp::command_buffer> &command_buffer,
    std::span<const barrier_cmd_t> barrier_cmds
  );

  static void update_ext_cache(const args_t &args);

public:
  static vk_runner create(const args_t &args);
  
  static void run(const vkpp::ptr<vkpp::command_buffer> &command_buffer, 
                  const args_t &args);
  
  static bool is_ext_changed(const resource_base *p_resource) 
  { 
    return get_runner_cache(p_resource).ext_changed; 
  }
};

} // namespace vkpp_rg_executor

#endif // VKPP_VK_RUNNER_HPP