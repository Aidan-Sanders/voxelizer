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

#include "vkpp/command_pool.hpp"

namespace vkpp 
{

ptr<command_pool> command_pool::create(
  const ptr<queue> &queue, 
  VkCommandPoolCreateFlags flags) 
{
  auto ret = std::make_shared<command_pool>();
  ret->m_queue_ptr = queue;

  VkCommandPoolCreateInfo create_info = {};
  create_info.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  create_info.queueFamilyIndex = queue->get_family_index();
  create_info.flags            = flags;
  if (vkCreateCommandPool(queue->get_device_ptr()->get_handle(), &create_info, nullptr, &ret->m_command_pool) != VK_SUCCESS)
    return nullptr;
  
  return ret;
}

VkResult command_pool::reset(VkCommandPoolResetFlags flags) const 
{
  return vkResetCommandPool(get_device_ptr()->get_handle(), m_command_pool, flags);
}

command_pool::~command_pool() 
{
  if (m_command_pool)
    vkDestroyCommandPool(m_queue_ptr->get_device_ptr()->get_handle(), m_command_pool, nullptr);
}

} // namespace vkpp