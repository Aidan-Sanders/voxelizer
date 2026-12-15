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

#ifndef VKPP_RG_STATIC_IMAGE_HPP
#define VKPP_RG_STATIC_IMAGE_HPP

#include <vkpp_rg/render_graph.hpp>

namespace vkpp_rg 
{

class input_image final : public vkpp_rg::external_image_base 
{
private:
  vkpp::ptr<vkpp::image_view> m_image_view;

public:
  inline input_image(vkpp_rg::parent par, 
                     vkpp::ptr<vkpp::image_view> image_view)
  : vkpp_rg::external_image_base(par) 
  {
    set_sync_type(external_sync_type::k_last_frame);
    set_vk_image_view(std::move(image_view));
  }

  inline input_image(vkpp_rg::parent par) 
  : vkpp_rg::external_image_base(par) 
  {
    set_sync_type(external_sync_type::k_last_frame);
  }

  inline ~input_image() final = default;

  inline void set_vk_image_view(vkpp::ptr<vkpp::image_view> image_view) 
  { 
    m_image_view = std::move(image_view); 
  }
  
  inline const vkpp::ptr<vkpp::image_view> &get_vk_image_view() const final 
  { 
    return m_image_view; 
  }
};

} // namespace vkpp_rg

#endif // VKPP_RG_STATIC_IMAGE_HPP