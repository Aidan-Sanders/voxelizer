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

#include "vkpp/buffer.hpp"
#include <memory>
#include <set>

namespace vkpp
{

ptr<buffer> buffer::create(
  const ptr<device> &device, 
  VkDeviceSize size, 
  VmaAllocationCreateFlags allocation_flags,
  VkBufferUsageFlags buffer_usage, 
  VmaMemoryUsage memory_usage,
  const std::vector<ptr<queue>> &access_queues)
{
  VkBufferCreateInfo create_info = {};
  create_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  create_info.size  = size;
  create_info.usage = buffer_usage;
  return create(device, create_info, allocation_flags, memory_usage, access_queues);
}

ptr<buffer> buffer::create(
  const ptr<device> &device, 
  const VkBufferCreateInfo &create_info,
  VmaAllocationCreateFlags allocation_flags, 
  VmaMemoryUsage memory_usage,
  const std::vector<ptr<queue>> &access_queues) 
{
	auto ret = std::make_shared<buffer>();
	ret->m_device_ptr = device;
	ret->m_size       = create_info.size;
	ret->m_usage      = create_info.usage;

	std::set<uint32_t> queue_family_set;
	for (auto &i : access_queues)
		queue_family_set.insert(i->get_family_index());
	
  std::vector<uint32_t> queue_families{
    queue_family_set.begin(), 
    queue_family_set.end()
  };

	VkBufferCreateInfo new_info{create_info};
	if (queue_families.size() <= 1) {
		new_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	} else {
		new_info.sharingMode = VK_SHARING_MODE_CONCURRENT;
		new_info.queueFamilyIndexCount = queue_families.size();
		new_info.pQueueFamilyIndices = queue_families.data();
	}

	VmaAllocationCreateInfo alloc_create_info = {};
	alloc_create_info.usage = memory_usage;
	alloc_create_info.flags = allocation_flags;

	VmaAllocationInfo allocation_info;

	if (vmaCreateBuffer(
    ret->get_allocator_handle(), &new_info, &alloc_create_info, 
    &ret->m_buffer, &ret->m_allocation, &allocation_info) != VK_SUCCESS)
		return nullptr;
	
  ret->m_mapped_ptr = allocation_info.pMappedData;

	if (ret->get_allocator_handle() == device->get_device_address_allocator_handle()) 
  {
		VkBufferDeviceAddressInfo device_address_info = {
      .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
		  .buffer = ret->m_buffer
    };
		
    ret->m_address = vkGetBufferDeviceAddress(
      device->get_handle(), &device_address_info
    );
	}

	return ret;
}

void *buffer::map() const 
{
	void *ret;
	vmaMapMemory(get_allocator_handle(), m_allocation, &ret);
	return ret;
}

void buffer::unmap() const 
{ 
  vmaUnmapMemory(get_allocator_handle(), m_allocation); 
}

buffer::~buffer() 
{
	if (m_buffer)
		vmaDestroyBuffer(get_allocator_handle(), m_buffer, m_allocation);
}

}; // namespace vkpp