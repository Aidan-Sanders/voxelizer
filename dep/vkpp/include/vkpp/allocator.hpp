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

#ifndef VKPP_ALLOCATOR_HPP
#define VKPP_ALLOCATOR_HPP

#include "device_object_base.hpp"
#include <vk_mem_alloc.h>

namespace vkpp 
{

class allocator : public device_object_base 
{
protected:
  ptr<device> m_device_ptr;
  VmaAllocator m_allocator{VK_NULL_HANDLE};

public:
  static VmaAllocator create_handle(const ptr<device> &device_ptr,
                                    const VmaAllocatorCreateInfo &create_info);

  static ptr<allocator> create(const ptr<device> &device_ptr, 
                               const VmaAllocatorCreateInfo &create_info);

  inline static ptr<allocator> create(const ptr<device> &device_ptr, 
                                      VmaAllocatorCreateFlags flags) 
  {
    return create(device_ptr, VmaAllocatorCreateInfo{.flags = flags});
  }

  inline static ptr<allocator> create_for_as(const ptr<device> &device_ptr) 
  {
    return create(device_ptr, VmaAllocatorCreateInfo{
      .flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT
    });
  }
  const ptr<device> &get_device_ptr() const final { return m_device_ptr; }
  
  VmaAllocator get_handle() const { return m_allocator; }
  
  ~allocator() override;
};

} // namespace vkpp

#endif // VKPP_ALLOCATOR_HPP
