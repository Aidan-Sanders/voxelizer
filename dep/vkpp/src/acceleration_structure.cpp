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

#include <vkpp/acceleration_structure.hpp>

namespace vkpp 
{

ptr<acceleration_structure> acceleration_structure::create(const ptr<buffer_base> &buffer,
                                                           VkAccelerationStructureCreateInfoKHR create_info) 
{
  create_info.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
  create_info.buffer = buffer->get_handle();

  VkAccelerationStructureKHR accel_struct = VK_NULL_HANDLE;
  if (vkCreateAccelerationStructureKHR(
    buffer->get_device_ptr()->get_handle(), 
    &create_info, nullptr, &accel_struct) != VK_SUCCESS)
    return nullptr;

  VkAccelerationStructureDeviceAddressInfoKHR device_address_info = {
    .sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR,
    .pNext = nullptr,
    .accelerationStructure = accel_struct
  };

  VkDeviceAddress device_address = vkGetAccelerationStructureDeviceAddressKHR(
    buffer->get_device_ptr()->get_handle(), &device_address_info);

  auto ret = make_ptr<acceleration_structure>();
  ret->m_buffer         = buffer;
  ret->m_accel_struct   = accel_struct;
  ret->m_device_address = device_address;
  ret->m_offset         = create_info.offset;
  ret->m_size           = create_info.size;
  return ret;
}

ptr<acceleration_structure> acceleration_structure::create(
  const ptr<device> &device, VkDeviceSize size,
  VkAccelerationStructureTypeKHR type,
  const std::vector<ptr<queue>> &access_queues) 
{
  return create(
    vkpp::buffer::create(device, size, 0,
                         VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR,
                         VMA_MEMORY_USAGE_AUTO, access_queues),
                         {.size = size, .type = type});
}

acceleration_structure::~acceleration_structure() 
{
  if (m_accel_struct != VK_NULL_HANDLE)
    vkDestroyAccelerationStructureKHR(
      m_buffer->get_device_ptr()->get_handle(), 
      m_accel_struct, nullptr);
}

} // namespace vkpp