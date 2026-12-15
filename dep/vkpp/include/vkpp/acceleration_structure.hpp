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

#ifndef VKPP_ACCELERATION_STRUCTURE_HPP
#define VKPP_ACCELERATION_STRUCTURE_HPP

#include "buffer.hpp"

namespace vkpp 
{

class acceleration_structure final : public device_object_base 
{
private:
	ptr<buffer_base> m_buffer;
	VkAccelerationStructureKHR m_accel_struct{VK_NULL_HANDLE};
	VkDeviceAddress m_device_address{};
	VkDeviceSize m_offset, m_size;

public:
	static ptr<acceleration_structure> create(
    const ptr<buffer_base>& buffer,
	  VkAccelerationStructureCreateInfoKHR create_info);
	
  static ptr<acceleration_structure> create(
    const ptr<device> &device, VkDeviceSize size,
	  VkAccelerationStructureTypeKHR type,
	  const std::vector<ptr<queue>> &access_queues = {});

	~acceleration_structure() final;

	inline const ptr<device>& get_device_ptr() const { return m_buffer->get_device_ptr(); }
	inline const ptr<buffer_base> &get_buffer() const { return m_buffer; }
	inline VkDeviceAddress get_device_address() const { return m_device_address; }
	// const reference for its pointer
	inline const VkAccelerationStructureKHR &get_handle() const { return m_accel_struct; }
	inline VkDeviceSize get_offset() const { return m_offset; }
	inline VkDeviceSize get_size() const { return m_size; }
};

} // namespace vkpp

#endif // VKPP_ACCELERATION_STRUCTURE_HPP
