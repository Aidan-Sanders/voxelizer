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

#ifndef VKPP_RG_CLEAR_BUFFER_PASS_HPP
#define VKPP_RG_CLEAR_BUFFER_PASS_HPP

#include <vkpp_rg/render_graph.hpp>

namespace vkpp_rg 
{

class buffer_fill_pass final : public transfer_pass_base 
{
private:
  uint32_t m_data{};

public:
  inline buffer_fill_pass(parent par, 
                          const vkpp_rg::buffer &dst, 
                          uint32_t data = 0)
  : transfer_pass_base(par), m_data{data} 
  {
    add_input<vkpp_rg::usage::k_transfer_buffer_dst, 
              VK_PIPELINE_STAGE_2_CLEAR_BIT>({"dst"}, dst);
  }

  inline ~buffer_fill_pass() final = default;

  inline void cmd_execute(
    const vkpp::ptr<vkpp::command_buffer> &command_buffer) const final 
  {
    const auto &buffer_view = get_input_buffer({"dst"})->get_buffer_view();
    vk_cmd_fill_buffer(command_buffer->get_handle(), 
                       buffer_view.buffer->get_handle(), 
                       buffer_view.offset,
                       buffer_view.size, m_data);
  }

  inline auto get_dst_output() { return make_buffer_output({"dst"}); }
};

} // namespace vkpp_rg

#endif // VKPP_RG_CLEAR_BUFFER_PASS_HPP