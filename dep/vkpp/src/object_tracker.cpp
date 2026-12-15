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

#include "vkpp/object_tracker.hpp"

namespace vkpp {

void object_tracker::track(const ptr<fence> &fence,
                           const std::vector<ptr<device_object_base>> &objects) 
{
  if (objects.empty()) return;
  m_tracker.emplace(fence, std::move(objects));
}

bool object_tracker::update() 
{
  auto initial_size = m_tracker.size();
  std::erase_if(m_tracker, [](const auto &entry) {
    return entry.first->signaled();
  });
  return m_tracker.size() < initial_size;
}

void object_tracker::join() 
{
  if (m_tracker.empty()) return;

  std::vector<ptr<fence>> fences;
  fences.reserve(m_tracker.size());

  for (const auto &entry : m_tracker)
    fences.push_back(entry.first);

  fence_group(fences).wait();
  m_tracker.clear();
}

object_tracker::~object_tracker() { join(); }

} // namespace vkpp