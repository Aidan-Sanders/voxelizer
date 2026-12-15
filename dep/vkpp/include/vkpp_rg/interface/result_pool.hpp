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

#ifndef VKPP_RG_RESULT_POOL_HPP
#define VKPP_RG_RESULT_POOL_HPP

#include "alias.hpp"
#include "pool.hpp"

namespace vkpp_rg::interface 
{

template <typename _derived> 
class result_pool : public pool<_derived, variant<output_buffer_alias, 
                                                  output_image_alias>> 
{
private:
  using pool_base = pool<_derived, variant<output_buffer_alias, 
                                           output_image_alias>>;

public:
  inline result_pool() = default;
  inline ~result_pool() override = default;

  inline const auto &get_result_pool_data() const 
  { 
    return pool_base::get_pool_data(); 
  }

protected:
  inline void add_result(const pool_key &result_key, 
                         const output_image_alias &image) 
  {
    static_cast<object_base *>(
      static_cast<_derived *>(this))->emit_event(event::k_result_changed);
    pool_base::template construct<output_image_alias>(result_key, image);
  }

  inline void add_result(const pool_key &result_key, 
                         const output_buffer_alias &buffer) 
  {
    static_cast<object_base *>(
      static_cast<_derived *>(this))->emit_event(event::k_result_changed);
    pool_base::template construct<output_buffer_alias>(result_key, buffer);
  }

  inline void clear_results() 
  {
    static_cast<object_base *>(
      static_cast<_derived *>(this))->emit_event(event::k_result_changed);
    pool_base::clear();
  }
};

} // namespace vkpp_rg::interface

#endif // VKPP_RESULT_POOL_HPP