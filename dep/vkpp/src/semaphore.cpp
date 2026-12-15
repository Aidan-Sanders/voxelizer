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

#include "vkpp/semaphore.hpp"

namespace vkpp {

ptr<semaphore> semaphore::create(const ptr<device> &device) 
{
  auto ret = std::make_shared<semaphore>();
  ret->m_device_ptr = device;

  VkSemaphoreCreateInfo info = {};
  info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
  if (vkCreateSemaphore(
    device->get_handle(), 
    &info, 
    nullptr, 
    &ret->m_semaphore) != VK_SUCCESS)
    return nullptr;
  
  return ret;
}

semaphore::~semaphore() 
{
  if (m_semaphore)
    vkDestroySemaphore(m_device_ptr->get_handle(), m_semaphore, nullptr);
}

semaphore_group::semaphore_group(const std::initializer_list<ptr<semaphore>> &semaphores) { initialize(semaphores); }

semaphore_group::semaphore_group(const std::vector<ptr<semaphore>> &semaphores) { initialize(semaphores); }

void semaphore_group::initialize(const std::vector<ptr<semaphore>> &semaphores) 
{
  m_semaphores.clear();
  for (const auto &i : semaphores)
    m_semaphores.push_back(i->get_handle());
}

semaphore_stage_group::semaphore_stage_group(
    const std::initializer_list<std::pair<ptr<semaphore>, VkPipelineStageFlags>> &stage_semaphores) 
{
  initialize(stage_semaphores);
}

semaphore_stage_group::semaphore_stage_group(
  const std::vector<std::pair<ptr<semaphore>, VkPipelineStageFlags>> &stage_semaphores) 
{
  initialize(stage_semaphores);
}

void semaphore_stage_group::initialize(
  const std::vector<std::pair<ptr<semaphore>, VkPipelineStageFlags>> &stage_semaphores) 
{
  m_semaphores.clear();
  m_stages.clear();
  for (const auto &i : stage_semaphores) 
  {
    m_semaphores.push_back(i.first->get_handle());
    m_stages.push_back(i.second);
  }
}

} // namespace vkpp