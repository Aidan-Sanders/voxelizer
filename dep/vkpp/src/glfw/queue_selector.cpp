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

#include "vkpp/queue_selector.hpp"
#include "vkpp/physical_device.hpp"
#include "vkpp/surface.hpp"
#include <optional>

namespace vkpp {

generic_present_queue_selector::generic_present_queue_selector(
  ptr<queue> *p_generic_queue, 
  const ptr<surface> &surface,
  ptr<present_queue> *p_present_queue)
: m_p_generic_queue(p_generic_queue), 
  m_surface(surface), 
  m_p_present_queue(p_present_queue) {}

std::vector<queue_selection>
generic_present_queue_selector::operator()(const ptr<const physical_device> &physical_device) const 
{
  const auto &families = physical_device->get_queue_family_properties();
  if (families.empty())
    return {};

  std::optional<uint32_t> generic_queue_family, present_queue_family;

  // generic queue and present queue
  for (uint32_t i = 0; i < families.size(); ++i) {
    VkQueueFlags flags = families[i].queueFlags;
    if ((flags & VK_QUEUE_GRAPHICS_BIT) && (flags & VK_QUEUE_TRANSFER_BIT) && (flags & VK_QUEUE_COMPUTE_BIT)) {
      generic_queue_family = i;

      if (physical_device->get_queue_surface_support(i, m_surface)) {
        present_queue_family = i;
        break;
      }
    }
  }
  
  // present queue fallback
  if (!present_queue_family.has_value())
    for (uint32_t i = 0; i < families.size(); ++i) {
      if (physical_device->get_queue_surface_support(i, m_surface)) {
        present_queue_family = i;
        break;
      }
    }

  if (generic_queue_family.has_value() && present_queue_family.has_value()) {
    return {{m_surface, m_p_present_queue, present_queue_family.value(), 0},
            {m_p_generic_queue, generic_queue_family.value(), 0}};
  }
  return {};
}

generic_present_transfer_queue_selector::generic_present_transfer_queue_selector(
  ptr<queue> *p_generic_queue,
  ptr<queue> *p_transfer_queue,
  const ptr<surface> &surface,
  ptr<present_queue> *p_present_queue)
: m_p_generic_queue(p_generic_queue), 
  m_p_transfer_queue(p_transfer_queue), 
  m_surface(surface),
  m_p_present_queue(p_present_queue) {}

std::vector<queue_selection>
generic_present_transfer_queue_selector::operator()(
  const ptr<const physical_device> &physical_device) const 
{
  const auto &families = physical_device->get_queue_family_properties();
  if (families.empty())
    return {};

  std::optional<uint32_t> generic_queue_family, transfer_queue_family, present_queue_family;

  // generic queue and present queue
  for (uint32_t i = 0; i < families.size(); ++i) {
    VkQueueFlags flags = families[i].queueFlags;
    if ((flags & VK_QUEUE_GRAPHICS_BIT) && (flags & VK_QUEUE_TRANSFER_BIT) && (flags & VK_QUEUE_COMPUTE_BIT)) {
      generic_queue_family = i;
      transfer_queue_family = i;

      if (physical_device->get_queue_surface_support(i, m_surface)) {
        present_queue_family = i;
        break;
      }
    }
  }

  // find standalone transfer queue
  for (uint32_t i = 0; i < families.size(); ++i) {
    VkQueueFlags flags = families[i].queueFlags;
    if ((flags & VK_QUEUE_TRANSFER_BIT) && !(flags & VK_QUEUE_GRAPHICS_BIT) && !(flags & VK_QUEUE_COMPUTE_BIT)) {
      transfer_queue_family = i;
    }
  }

  // present queue fallback
  if (!present_queue_family.has_value())
    for (uint32_t i = 0; i < families.size(); ++i) {
      if (physical_device->get_queue_surface_support(i, m_surface)) {
        present_queue_family = i;
        break;
      }
    }

  if (generic_queue_family.has_value() && transfer_queue_family.has_value() && present_queue_family.has_value())
    return {{m_surface, m_p_present_queue, present_queue_family.value(), 0},
            {m_p_generic_queue, generic_queue_family.value(), 0},
            {m_p_transfer_queue, transfer_queue_family.value(), 1}};
  return {};
}

} // namespace vkpp