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

#include "vkpp/fence.hpp"

namespace vkpp {

ptr<fence> fence::create(const ptr<device> &device, VkFenceCreateFlags flags) 
{
  auto ret = std::make_shared<fence>();
  ret->m_device_ptr = device;

  VkFenceCreateInfo info = {};
  info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  info.flags = flags;
  if (vkCreateFence(device->get_handle(), &info, nullptr, &ret->m_fence) != VK_SUCCESS)
    return nullptr;

  return ret;
}

bool fence::signaled() const 
{ 
  return vkGetFenceStatus(m_device_ptr->get_handle(), m_fence) == VK_SUCCESS; 
}

fence::~fence() 
{
  if (m_fence)
    vkDestroyFence(m_device_ptr->get_handle(), m_fence, nullptr);
}

VkResult fence::wait(uint64_t timeout) const 
{
  return vkWaitForFences(m_device_ptr->get_handle(), 1, &m_fence, VK_TRUE, timeout);
}

VkResult fence::reset() const 
{ 
  return vkResetFences(m_device_ptr->get_handle(), 1, &m_fence); 
}

fence_group::fence_group(const std::initializer_list<ptr<fence>> &fences) 
{ 
  initialize(fences); 
}

fence_group::fence_group(const std::vector<ptr<fence>> &fences) 
{ 
  initialize(fences); 
}

void fence_group::initialize(const std::vector<ptr<fence>> &fences) 
{
  m_fences.clear();
  m_fences.reserve(fences.size());
  m_device = fences.front()->get_device_ptr()->get_handle();
  for (const auto &i : fences)
    m_fences.push_back(i->get_handle());
}

VkResult fence_group::reset() const 
{ 
  return vkResetFences(m_device, m_fences.size(), m_fences.data()); 
}

VkResult fence_group::wait(VkBool32 wait_all, uint64_t timeout) const 
{
  return vkWaitForFences(m_device, m_fences.size(), m_fences.data(), wait_all, timeout);
}

} // namespace vkpp