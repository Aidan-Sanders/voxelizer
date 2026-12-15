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

#ifndef VKPP_RG_STATIC_BUFFER_HPP
#define VKPP_RG_STATIC_BUFFER_HPP

#include <vkpp_rg/render_graph.hpp>

namespace vkpp_rg 
{

class input_buffer final : public vkpp_rg::external_buffer_base 
{
private:
  buffer_view m_buffer_view;

public:
  inline input_buffer(vkpp_rg::parent par, 
                      const vkpp::ptr<vkpp::buffer_base> &buffer)
  : vkpp_rg::external_buffer_base(par) 
  {
    set_buffer_view(buffer);
    set_sync_type(external_sync_type::k_last_frame);
  }

  inline input_buffer(vkpp_rg::parent par, buffer_view buffer_view) 
  : vkpp_rg::external_buffer_base(par) 
  {
    set_buffer_view(std::move(buffer_view));
    set_sync_type(external_sync_type::k_last_frame);
  }

  inline input_buffer(vkpp_rg::parent par) 
  : vkpp_rg::external_buffer_base(par) 
  {
    set_sync_type(external_sync_type::k_last_frame);
  }

  inline ~input_buffer() final = default;
  
  inline void set_buffer_view(const vkpp::ptr<vkpp::buffer_base> &buff) 
  {
    m_buffer_view = {
      .buffer = buff, 
      .offset = 0, 
      .size = buff->get_size()};
  }

  inline void set_buffer_view(buffer_view buff_view) 
  { 
    m_buffer_view = std::move(buff_view); 
  }
  
  inline const buffer_view &get_buffer_view() const final 
  { 
    return m_buffer_view; 
  }
};

} // namespace vkpp_rg

#endif // VKPP_RG_STATIC_BUFFER_HPP