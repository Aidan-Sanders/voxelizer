//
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

#ifdef VKPP_ENABLE_GLFW
#ifndef VKPP_FRAME_MANAGER_HPP
#define VKPP_FRAME_MANAGER_HPP

#include "command_buffer.hpp"
#include "fence.hpp"
#include "image_view.hpp"
#include "semaphore.hpp"
#include "swapchain.hpp"
#include "swapchain_image.hpp"
#include <functional>

namespace vkpp
{

class frame_manager : public device_object_base
{
public:
  using resize_func = std::function<void(const VkExtent2D &)>;

private:
  bool m_resized{false};
  uint32_t m_current_frame{0}, m_current_image_index{0}, m_frame_count{0};
  mutable resize_func m_resize_func;

  ptr<swapchain> m_swapchain;
  std::vector<ptr<swapchain_image>> m_swapchain_images;
  std::vector<ptr<image_view>> m_swapchain_image_views;
  std::vector<const fence *> m_image_fences;

  std::vector<ptr<fence>> m_frame_fences;
  std::vector<ptr<semaphore>> m_render_done_semaphores;
  std::vector<ptr<semaphore>> m_acquire_done_semaphores;
  std::vector<ptr<vkpp::command_buffer>> m_frame_command_buffers;

  void initialize(const ptr<queue> &graphics_queue, 
                  const ptr<present_queue> &present_queue, 
                  bool use_vsync,
                  uint32_t frame_count, 
                  VkImageUsageFlags image_usage);
  
  void recreate_swapchain();

public:
  static ptr<frame_manager> create(const ptr<queue> &graphics_queue, 
                                   const ptr<present_queue> &present_queue,
                                   bool use_vsync, uint32_t frame_count = 3,
                                   VkImageUsageFlags image_usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);

  ~frame_manager() override = default;

  inline const ptr<vkpp::device> &get_device_ptr() const override {
    return m_swapchain->get_device_ptr();
  }

  void set_resize_func(const resize_func &resize_func) {
    m_resize_func = resize_func; 
  }

  void set_call_resize_func(const resize_func& resize_func) {
    m_resize_func = resize_func;
    m_resize_func(m_swapchain->get_extent());
  }

  void resize() { m_resized = true; }

  bool new_frame();

  void render();

  void wait_idle() const;

  [[nodiscard]] uint32_t get_current_frame() const { 
    return m_current_frame; 
  }

  [[nodiscard]] uint32_t get_current_image_index() const { 
    return m_current_image_index; 
  }

  [[nodiscard]] const ptr<command_buffer> &get_current_command_buffer() const {
    return m_frame_command_buffers[m_current_frame]; 
  }

  [[nodiscard]] const ptr<swapchain> &get_swapchain() const { 
    return m_swapchain; 
  }

  [[nodiscard]] const std::vector<ptr<swapchain_image>> &get_swapchain_images() const { 
    return m_swapchain_images; 
  }

  [[nodiscard]] const std::vector<ptr<image_view>> &get_swapchain_image_views() const {
    return m_swapchain_image_views; 
  }

  [[nodiscard]] const ptr<swapchain_image> &get_current_swapchain_image() const {
    return m_swapchain_images[m_current_image_index]; 
  }

  [[nodiscard]] const ptr<image_view> &get_current_swapchain_image_view() const {
    return m_swapchain_image_views[m_current_image_index]; 
  }

  [[nodiscard]] VkExtent2D get_extent() const { 
    return m_swapchain->get_extent(); 
  }

  void cmd_pipeline_set_screen_size(const ptr<vkpp::command_buffer> &command_buffer) const;
};

} // namespace vkpp

#endif // VKPP_FRAME_MANAGER_HPP

#endif // VKPP_ENABLE_GLFW
