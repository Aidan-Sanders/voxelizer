#pragma once
#include "renderer_backend.hpp"

class renderer_vulkan : public renderer_backend 
{
public:
  vkpp::ptr<vkpp::device> m_device;
  vkpp::ptr<vkpp::queue> m_generic_queue;
  vkpp::ptr<vkpp::present_queue> m_present_queue;
  vkpp::ptr<vkpp::frame_manager> m_frame_manager;
  vkpp::ptr<vkpp::render_pass> m_render_pass;
  vkpp::ptr<vkpp::command_pool> m_command_pool;
  vkpp::ptr<vkpp::imgui_renderer> m_imgui_renderer;
  std::vector<std::shared_ptr<vkpp::framebuffer>> m_framebuffers;
  vkpp::ptr<octree_storage> m_octree;

  ~renderer_vulkan() override;

  bool initialize(glfw::window& wnd) override;
  void render(glfw::window& wnd, const float& delta) override;

private:
  void resize();
  int m_current_view_type = VIEW_ITERATIONS;
  bool m_beam_enable{false};
  int m_depth, m_beam_depth;
  float m_projection_factor;
  float m_projection_factor_scale = 1.0f;
  float m_projection_factor_bias = 0.0f;
};


