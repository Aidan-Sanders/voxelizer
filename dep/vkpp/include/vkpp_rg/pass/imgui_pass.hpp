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

#ifdef VKPP_ENABLE_IMGUI
#ifndef VKPP_RG_IMGUI_PASS_HPP
#define VKPP_RG_IMGUI_PASS_HPP

#include <vkpp/imgui_renderer.hpp>
#include <vkpp_rg/render_graph.hpp>

namespace vkpp_rg 
{

class imgui_pass final : public graphics_pass_base 
{
private:
  mutable vkpp::ptr<vkpp::imgui_renderer> m_imgui_renderer;

public:
  inline imgui_pass(parent par, const image &img) 
  : graphics_pass_base(par) 
  {
    add_color_attachment_input<vkpp_rg::usage::k_color_attachment_rw>(
      0, {"out"}, img);
  }

  inline ~imgui_pass() final = default;

  inline vkpp::ptr<vkpp::graphics_pipeline> create_pipeline() const final 
  {
    m_imgui_renderer = vkpp::imgui_renderer::create(get_vk_render_pass(), 
                                                    get_subpass(), 1);
    return nullptr;
  }

  inline void cmd_execute(
    const vkpp::ptr<vkpp::command_buffer> &command_buffer) const final 
  {
    m_imgui_renderer->cmd_draw_pipeline(command_buffer, 0);
  }
  
  inline auto get_image_output() { return make_image_output({"out"}); }
};

} // namespace vkpp_rg

#endif // VKPP_RG_IMGUI_PASS_HPP
#endif // VKPP_ENABLE_IMGUI