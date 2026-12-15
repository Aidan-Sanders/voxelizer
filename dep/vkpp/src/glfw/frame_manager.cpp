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

#include "vkpp/frame_manager.hpp"
#include <iostream>

namespace vkpp {

void frame_manager::recreate_swapchain() 
{
  GLFWwindow *window = m_swapchain->get_present_queue_ptr()->get_surface_ptr()->get_glfw_window();
  int width = 0, height = 0;
  glfwGetFramebufferSize(window, &width, &height);
  while (width == 0 || height == 0) {
    glfwGetFramebufferSize(window, &width, &height);
    glfwWaitEvents();
  }

  for (const auto &i : m_frame_fences)
    i->wait();

  m_swapchain = swapchain::create(m_swapchain);
  m_swapchain_images = vkpp::swapchain_image::create(m_swapchain);
  m_swapchain_image_views.clear();
  m_swapchain_image_views.resize(m_swapchain->get_image_count());
  for (uint32_t i = 0; i < m_swapchain->get_image_count(); ++i)
    m_swapchain_image_views[i] = vkpp::image_view::create(m_swapchain_images[i]);

  if (m_resize_func)
		m_resize_func(get_extent());
}

void frame_manager::initialize(
  const ptr<queue> &graphics_queue, 
  const ptr<present_queue> &present_queue, 
  bool use_vsync,
  uint32_t frame_count, 
  VkImageUsageFlags image_usage) 
{
  m_swapchain = vkpp::swapchain::create(graphics_queue, present_queue, use_vsync, image_usage);
  m_swapchain_images = vkpp::swapchain_image::create(m_swapchain);
  m_swapchain_image_views.resize(m_swapchain->get_image_count());
  for (uint32_t i = 0; i < m_swapchain->get_image_count(); ++i)
    m_swapchain_image_views[i] = vkpp::image_view::create(m_swapchain_images[i]);

  m_frame_count = frame_count;
  m_image_fences.resize(m_swapchain->get_image_count(), nullptr);

  m_frame_fences.resize(frame_count);
  m_render_done_semaphores.resize(frame_count);
  m_acquire_done_semaphores.resize(frame_count);
  m_frame_command_buffers.resize(frame_count);

  for (uint32_t i = 0; i < frame_count; ++i) 
  {
    m_frame_fences[i]            = fence::create(m_swapchain->get_device_ptr(), VK_FENCE_CREATE_SIGNALED_BIT);
    m_render_done_semaphores[i]  = semaphore::create(m_swapchain->get_device_ptr());
    m_acquire_done_semaphores[i] = semaphore::create(m_swapchain->get_device_ptr());
    m_frame_command_buffers[i]   = vkpp::command_buffer::create(vkpp::command_pool::create(graphics_queue));
  }

  if (m_resize_func)
		m_resize_func(get_extent());
}

bool frame_manager::new_frame()
{
  m_frame_fences[m_current_frame]->wait();

  VkResult result = m_swapchain->acquire_next_image(&m_current_image_index, m_acquire_done_semaphores[m_current_frame], nullptr);
  if (result == VK_ERROR_OUT_OF_DATE_KHR) 
  {
    recreate_swapchain();
    return false;
  }
  else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) 
  {
    throw std::runtime_error("failed to acquire swap chain image!");
  }

  if (m_image_fences[m_current_image_index])
    m_image_fences[m_current_image_index]->wait();
  m_image_fences[m_current_image_index] = m_frame_fences[m_current_frame].get();

  // reset frame command buffer
  m_frame_command_buffers[m_current_frame]->get_command_pool_ptr()->reset();

  return true;
}

void frame_manager::render() 
{
  m_frame_fences[m_current_frame]->reset();
  m_frame_command_buffers[m_current_frame]->submit(
    {{m_acquire_done_semaphores[m_current_frame], 
    VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT}},
    {m_render_done_semaphores[m_current_frame]}, 
    m_frame_fences[m_current_frame]);
  VkResult result = m_swapchain->present(m_current_image_index, {m_render_done_semaphores[m_current_frame]});
  if (result == VK_ERROR_OUT_OF_DATE_KHR 
   || result == VK_SUBOPTIMAL_KHR || m_resized) 
  {
		m_resized = false;
		recreate_swapchain();
	}
	m_current_frame = (m_current_frame + 1u) % m_frame_count;
}

void frame_manager::wait_idle() const 
{
  for (const auto &i : m_frame_fences)
    i->wait();
}

ptr<frame_manager> frame_manager::create(
  const ptr<queue> &graphics_queue, 
  const ptr<present_queue> &present_queue,
  bool use_vsync, 
  uint32_t frame_count, 
  VkImageUsageFlags image_usage) 
{
  auto ret = std::make_shared<frame_manager>();
  ret->initialize(graphics_queue, present_queue, use_vsync, frame_count, image_usage);
  return ret;
}

void frame_manager::cmd_pipeline_set_screen_size(
  const ptr<vkpp::command_buffer> &command_buffer) const 
{
  VkExtent2D extent = m_swapchain->get_extent();
  VkRect2D scissor = {};
  scissor.extent = extent;
  command_buffer->cmd_set_scissor({scissor});
  
  VkViewport viewport = {};
  viewport.width = (float)extent.width;
  viewport.height = (float)extent.height;
  viewport.maxDepth = 1.0f;
  command_buffer->cmd_set_viewport({viewport});
}

} // namespace vkpp