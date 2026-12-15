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

#ifndef VKPP_DESCRIPTOR_SET_HPP
#define VKPP_DESCRIPTOR_SET_HPP

#include "buffer_base.hpp"
#include "descriptor_pool.hpp"
#include "descriptor_set_layout.hpp"
#include "device_object_base.hpp"
#include "image_view.hpp"
#include "sampler.hpp"
#include <memory>

namespace vkpp 
{
  
class descriptor_set : public device_object_base 
{
private:
  ptr<descriptor_pool> m_descriptor_pool_ptr;
  ptr<descriptor_set_layout> m_descriptor_set_layout_ptr;
  VkDescriptorSet m_descriptor_set{VK_NULL_HANDLE};

public:
  static ptr<descriptor_set> create(
    const ptr<descriptor_pool> &descriptor_pool,
    const ptr<descriptor_set_layout> &descriptor_set_layout
  );

  static std::vector<ptr<descriptor_set>>
  create_multiple(
    const ptr<descriptor_pool> &descriptor_pool,
    const std::vector<ptr<descriptor_set_layout>> &descriptor_set_layouts
  );

  void update_uniform_buffer(
    const ptr<buffer_base> &buffer, 
    uint32_t binding, 
    uint32_t array_element = 0,
    VkDeviceSize offset = 0, 
    VkDeviceSize range = VK_WHOLE_SIZE) const;

  void update_combined_image_sampler(
    const ptr<sampler> &sampler, 
    const ptr<image_view> &image_view, 
    uint32_t binding,
    uint32_t array_element = 0) const;

  void update_storage_buffer(
    const ptr<buffer_base> &buffer, 
    uint32_t binding, 
    uint32_t array_element = 0,
    VkDeviceSize offset = 0, 
    VkDeviceSize range = VK_WHOLE_SIZE) const;

  void update_storage_image(
    const ptr<image_view> &image_view, 
    uint32_t binding, 
    uint32_t array_element = 0) const;
  
  void update_input_attachment(
    const ptr<image_view> &image_view, 
    uint32_t binding, 
    uint32_t array_element = 0) const;

  VkDescriptorSet get_handle() const { return m_descriptor_set; }

  const ptr<device> &get_device_ptr() const override 
  {
    return m_descriptor_pool_ptr->get_device_ptr(); 
  }

  const ptr<descriptor_pool> &get_descriptor_pool_ptr() const 
  { 
    return m_descriptor_pool_ptr; 
  }

  const ptr<descriptor_set_layout> &get_descriptor_set_layout_ptr() const 
  { 
    return m_descriptor_set_layout_ptr; 
  }

  ~descriptor_set() override;
};

} // namespace vkpp

#endif // VKPP_DESCRIPTOR_SET_HPP
