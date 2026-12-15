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

#ifndef VKPP_RG_RESOURCE_POOL_HPP
#define VKPP_RG_RESOURCE_POOL_HPP

#include "pool.hpp"
#include "resource.hpp"

namespace vkpp_rg::interface 
{

template <typename _derived>
class resource_pool : public pool<_derived, 
  variant<
    managed_buffer, combined_buffer, 
    external_buffer_base, managed_image,
    combined_image, external_image_base>>
{
private:
  using pool_base = pool<_derived, 
    variant<managed_buffer, combined_buffer, 
            external_buffer_base, managed_image,
            combined_image, external_image_base>>;

public:
  inline resource_pool() = default;
  inline ~resource_pool() override = default;

  inline const auto &get_resource_pool_data() const 
  { 
    return pool_base::get_pool_data(); 
  }

protected:
  template <typename _type, typename... _args, typename = std::enable_if_t<
       std::is_base_of_v<buffer_base, _type> 
    || std::is_base_of_v<image_base, _type>>>
  inline _type *create_resource(const pool_key &resource_key, 
                                _args &&...args) 
  {
    static_cast<object_base *>(
      static_cast<_derived *>(this))->emit_event(event::k_resource_changed);
   
    return pool_base::template construct<_type>(
      resource_key, std::forward<_args>(args)...);
  }

  inline void delete_resource(const pool_key &resource_key) 
  {
    static_cast<object_base *>(
      static_cast<_derived *>(this))->emit_event(event::k_resource_changed);
    return pool_base::release(resource_key);
  }

  template <typename _buffer_type = buffer_base, typename = std::enable_if_t<
    std::is_base_of_v<buffer_base, _buffer_type> ||
    std::is_same_v<buffer_base, _buffer_type>>>
  inline _buffer_type *get_buffer_resource(
    const pool_key &resource_buffer_key) const 
  {
    return pool_base::template get<_buffer_type>(resource_buffer_key);
  }
  
  template <typename _image_type = image_base, typename = std::enable_if_t<
    std::is_base_of_v<image_base, _image_type> ||
    std::is_same_v<image_base, _image_type>>>
  inline _image_type *get_image_resource(
    const pool_key &resource_image_key) const 
  {
    return pool_base::template get<_image_type>(resource_image_key);
  }

  template <typename _resource_type = resource_base, typename = std::enable_if_t<
    std::is_base_of_v<resource_base, _resource_type> ||
    std::is_same_v<resource_base, _resource_type>>>
  inline _resource_type *get_resource(const pool_key &resource_image_key) const 
  {
    return pool_base::template get<_resource_type>(resource_image_key);
  }

  inline void clear_resources() 
  {
    static_cast<object_base *>(
      static_cast<_derived *>(this))->emit_event(event::k_resource_changed);
    pool_base::clear();
  }
};

} // namespace vkpp_rg::interface

#endif // VKPP_RESOURCE_POOL_HPP