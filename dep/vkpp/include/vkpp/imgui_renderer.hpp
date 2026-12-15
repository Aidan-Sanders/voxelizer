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
#ifndef VKPP_IMGUI_RENDERER_HPP
#define VKPP_IMGUI_RENDERER_HPP

#include "buffer.hpp"
#include "command_buffer.hpp"
#include "command_pool.hpp"
#include "descriptor_pool.hpp"
#include "descriptor_set.hpp"
#include "graphics_pipeline.hpp"
#include "image.hpp"
#include "image_view.hpp"
#include "sampler.hpp"

namespace vkpp {

class imgui_renderer final : public base 
{
private:
  ptr<descriptor_set_layout> m_descriptor_set_layout;
  ptr<descriptor_pool> m_descriptor_pool;
  ptr<descriptor_set> m_descriptor_set;

  ptr<pipeline_layout> m_pipeline_layout;
  ptr<graphics_pipeline> m_pipeline;

  mutable std::vector<ptr<buffer>> m_vertex_buffers, m_index_buffers;

  void create_descriptor(const ptr<device> &device);

  void create_pipeline(const ptr<render_pass> &render_pass, uint32_t subpass);

  void setup_render_state(
    const ptr<command_buffer> &command_buffer, 
    int fb_width, int fb_height,
    uint32_t current_frame) const;

  void initialize(
    const ptr<render_pass> &render_pass, 
    uint32_t subpass, uint32_t frame_count);

public:
  inline ~imgui_renderer() override = default;
  
  inline static ptr<imgui_renderer> create(
    const ptr<render_pass> &render_pass, 
    uint32_t subpass, 
    uint32_t frame_count) 
  {
    auto ret = std::make_shared<imgui_renderer>();
    ret->initialize(render_pass, subpass, frame_count);
    return ret;
  }

  void cmd_draw_pipeline(
    const ptr<command_buffer> &command_buffer, 
    uint32_t current_frame) const;
};

} // namespace vkpp

#endif // VKPP_IMGUI_RENDERER_HPP

#endif // VKPP_ENABLE_IMGUI
