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

#ifndef VKPP_QUEUE_SELECTOR_HPP
#define VKPP_QUEUE_SELECTOR_HPP

#include "ptr.hpp"
#include <functional>
#include <map>
#include <memory>
#include <vector>
#include "volk.h"

namespace vkpp {

class device;
class queue;
class present_queue;
class surface;
class physical_device;

class queue_selection 
{
private:
  ptr<queue> *m_p_queue;
  ptr<surface> m_surface;
  uint32_t m_family, m_index_specifier;

public:
  inline queue_selection(
    ptr<queue> *p_queue, 
    uint32_t family, 
    uint32_t index_specifier)
  : m_p_queue{p_queue}, 
    m_family{family}, 
    m_index_specifier{index_specifier} {}

  inline uint32_t get_family() const { return m_family; }
  
  inline uint32_t get_index_specifier() const { return m_index_specifier; }
  
  inline ptr<queue> &get_queue_target_ref() { return *m_p_queue; }
  
  inline const ptr<surface> &get_surface_ptr() const { return m_surface; }
  
  inline bool is_present_queue() const { return m_surface != nullptr; }
  
  inline ptr<present_queue> &get_present_queue_target_ref() { return *((ptr<present_queue> *)m_p_queue); }

#ifdef VKPP_ENABLE_GLFW
public:
  inline queue_selection(
    const ptr<surface> &surface, 
    ptr<present_queue> *p_present_queue, 
    uint32_t family, 
    uint32_t index_specifier)
  : m_p_queue{(ptr<queue> *)p_present_queue}, 
    m_surface{surface}, 
    m_family{family}, 
    m_index_specifier{index_specifier} {}
#endif
};

using queue_selector_func = std::function<std::vector<queue_selection>(const ptr<const physical_device> &)>;

// default queue selectors
class generic_queue_selector 
{
private:
  ptr<queue> *m_p_generic_queue;

public:
  inline explicit generic_queue_selector(ptr<queue> *p_generic_queue) 
  : m_p_generic_queue{p_generic_queue} {}
  
  std::vector<queue_selection> operator()(const ptr<const physical_device> &) const;
};

#ifdef VKPP_ENABLE_GLFW

// default queue selectors
class generic_present_queue_selector 
{
private:
  ptr<surface> m_surface;
  ptr<queue> *m_p_generic_queue;
  ptr<present_queue> *m_p_present_queue;

public:
  generic_present_queue_selector(
    ptr<queue> *p_generic_queue, 
    const ptr<surface> &surface,
    ptr<present_queue> *p_present_queue);
  
  std::vector<queue_selection> operator()(const ptr<const physical_device> &) const;
};

// default queue selectors
class generic_present_transfer_queue_selector 
{
private:
  ptr<surface> m_surface;
  ptr<queue> *m_p_generic_queue, *m_p_transfer_queue;
  ptr<present_queue> *m_p_present_queue;

public:
  generic_present_transfer_queue_selector(
    ptr<queue> *p_generic_queue, 
    ptr<queue> *p_transfer_queue,
    const ptr<surface> &surface, 
    ptr<present_queue> *p_present_queue);
  
  std::vector<queue_selection> operator()(const ptr<const physical_device> &) const;
};
#endif

} // namespace vkpp

#endif // VKPP_QUEUE_SELECTOR_HPP
