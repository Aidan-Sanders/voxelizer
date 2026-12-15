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

#ifndef VKPP_RG_IMAGE_BLIT_PASS_HPP
#define VKPP_RG_IMAGE_BLIT_PASS_HPP

#include <vkpp_rg/render_graph.hpp>

namespace vkpp_rg 
{

class image_blit_pass final : public transfer_pass_base 
{
private:
  VkFilter m_filter{};

public:
	inline image_blit_pass(parent par, const vkpp_rg::image &src, 
                         const vkpp_rg::image &dst, VkFilter filter)
	: transfer_pass_base(par) 
  {
		m_filter = filter;
		add_input<vkpp_rg::usage::k_transfer_image_src, 
              VK_PIPELINE_STAGE_2_BLIT_BIT>({"src"}, src);
		add_input<vkpp_rg::usage::k_transfer_image_dst, 
              VK_PIPELINE_STAGE_2_BLIT_BIT>({"dst"}, dst);
	}
	
  inline ~image_blit_pass() final = default;

	inline void cmd_execute(
    const vkpp::ptr<vkpp::command_buffer> &command_buffer) const final 
  {
		command_buffer->cmd_blit_image(
      get_input_image({"src"})->get_vk_image_view(), 
      get_input_image({"dst"})->get_vk_image_view(),
		  m_filter);
	}

	inline auto get_dst_output() { return make_image_output({"dst"}); }
};

} // namespace vkpp_rg

#endif // VKPP_RG_IMAGE_BLIT_PASS_HPP