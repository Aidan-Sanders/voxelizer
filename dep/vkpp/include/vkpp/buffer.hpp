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

#ifndef VKPP_BUFFER_HPP
#define VKPP_BUFFER_HPP

#include "buffer_base.hpp"
#include "queue.hpp"
#include "vk_mem_alloc.h"
#include "volk.h"

namespace vkpp 
{

class buffer : public buffer_base 
{
private:
  ptr<device> m_device_ptr;
  VmaAllocation m_allocation{VK_NULL_HANDLE};
  void *m_mapped_ptr{};
  VkDeviceAddress m_address{};

  inline VmaAllocator get_allocator_handle() const 
  {
    return (m_usage & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) 
      ? m_device_ptr->get_device_address_allocator_handle()
		  : m_device_ptr->get_allocator_handle();
  }

public:
  static ptr<buffer> create(
    const ptr<device> &device, 
    const VkBufferCreateInfo &create_info,
    VmaAllocationCreateFlags allocation_flags,
    VmaMemoryUsage memory_usage = VMA_MEMORY_USAGE_AUTO,
    const std::vector<ptr<queue>> &access_queues = {});

  static ptr<buffer> create(
    const ptr<device> &device, 
    VkDeviceSize size, 
    VmaAllocationCreateFlags allocation_flags,
    VkBufferUsageFlags buffer_usage, 
    VmaMemoryUsage memory_usage = VMA_MEMORY_USAGE_AUTO,
    const std::vector<ptr<queue>> &access_queues = {});

  template <typename Iter>
  static ptr<buffer> create_staging(
    const ptr<device> &device, 
    Iter begin, 
    Iter end,
    const std::vector<ptr<queue>> &access_queues = {})
  {
    using T = typename std::iterator_traits<Iter>::value_type;    
    ptr<buffer> ret = create(device, (end - begin) * sizeof(T),
      VMA_ALLOCATION_CREATE_MAPPED_BIT | 
      VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
		  VK_BUFFER_USAGE_TRANSFER_SRC_BIT, 
      VMA_MEMORY_USAGE_AUTO,
      access_queues);
    ret->update_data(begin, end, 0);
    return ret;
  }

  // deprecated
  template <typename T, typename Writer>
	static ptr<buffer> create_staging(
    const ptr<device> &device, 
    VkDeviceSize count, 
    Writer &&writer_func,
    bool sequential_write = true, 
    const std::vector<ptr<queue>> &access_queues = {}) 
  {
		ptr<buffer> ret = create(
      device, count * sizeof(T),
      VMA_ALLOCATION_CREATE_MAPPED_BIT |
      (sequential_write ? VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
		                    : VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT),
		  VK_BUFFER_USAGE_TRANSFER_SRC_BIT, 
      VMA_MEMORY_USAGE_AUTO, 
      access_queues);    
		writer_func((T *)ret->m_mapped_ptr);
		return ret;
	}

  template <typename T>
  static ptr<buffer> create_staging(
    const ptr<device> &device, const T &data,
    const std::vector<ptr<queue>> &access_queues = {}) 
  {
    ptr<buffer> ret = create(device, sizeof(T),
      VMA_ALLOCATION_CREATE_MAPPED_BIT | 
      VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
		  VK_BUFFER_USAGE_TRANSFER_SRC_BIT, 
      VMA_MEMORY_USAGE_AUTO, 
      access_queues);
    ret->update_data(data, 0);
    return ret;
  }

  inline void *get_mapped_data() const { return m_mapped_ptr; }

  void *map() const;
  
  void unmap() const;

  inline VkDeviceAddress get_device_address() const { return m_address; }

  template <typename Iter> 
  inline void update_data(Iter begin, Iter end, uint32_t byte_offset = 0) const 
  {
    using T = typename std::iterator_traits<Iter>::value_type;
    if (m_mapped_ptr) 
    {
      std::copy(begin, end, (T *)((uint8_t *)get_mapped_data() + byte_offset));
    } 
    else 
    {
      std::copy(begin, end, (T *)((uint8_t *)map() + byte_offset));
      unmap();
    }
  }

  template <typename T> 
  inline void update_data(const T &data, uint32_t byte_offset = 0) const 
  {
    if (m_mapped_ptr) 
    {
      std::copy(&data, &data + 1, (T *)((uint8_t *)get_mapped_data() + byte_offset));
    } 
    else 
    {
      std::copy(&data, &data + 1, (T *)((uint8_t *)map() + byte_offset));
      unmap();
    }
  }

  inline const ptr<device> &get_device_ptr() const override { return m_device_ptr; }

  ~buffer() override;
};

} // namespace vkpp

#endif // VKPP_BUFFER_HPP
