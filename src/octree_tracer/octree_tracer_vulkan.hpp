#include "octree_tracer_base.hpp"

#include <vkpp/buffer.hpp>
#include <vkpp/command_buffer.hpp>
#include <vkpp/descriptor_set.hpp>
#include <vkpp/graphics_pipeline.hpp>
#include <vkpp/image.hpp>

#include <vkpp/glfw_helper.hpp>
#include <vkpp/frame_manager.hpp>
#include <vkpp/imgui_helper.hpp>
#include <vkpp/imgui_renderer.hpp>
#include <vkpp/instance.hpp>
#include <vkpp/queue.hpp>

#include "oasis/octree.hpp"
#include "oasis/octree_node.hpp"
#include "oasis/octree_encodings.hpp"

class octree_storage
{
public:
  static std::shared_ptr<octree_storage> create(const vkpp::ptr<vkpp::device> &device);
  void upload(const std::shared_ptr<vkpp::command_pool> &command_pool, ussvdag& dag);

  bool empty() const;
  const vkpp::ptr<vkpp::buffer>& get_buffer() const;
  const vkpp::ptr<vkpp::descriptor_set_layout>& get_descriptor_set_layout() const;
  const vkpp::ptr<vkpp::descriptor_set>& get_descriptor_set() const;
  uint32_t get_level() const;
  int& get_level_ref() { return m_level;}

private:
  vkpp::ptr<vkpp::buffer> m_buffer, m_staging_buffer;
  int m_level{8};
  vkpp::ptr<vkpp::descriptor_pool> m_descriptor_pool;
  vkpp::ptr<vkpp::descriptor_set_layout> m_descriptor_set_layout;
  vkpp::ptr<vkpp::descriptor_set> m_descriptor_set;
};

class octree_tracer_vulkan : public octree_tracer_base 
{
private:
  uint32_t m_width{800}, m_height{600};
  int m_viewtype{0};

  vkpp::ptr<octree_storage> m_octree_ptr;
  vkpp::ptr<camera_base> m_camera_ptr;

  vkpp::ptr<vkpp::descriptor_pool> m_descriptor_pool;
  vkpp::ptr<vkpp::descriptor_set_layout> m_descriptor_set_layout;

  vkpp::ptr<vkpp::pipeline_layout> m_main_pipeline_layout;
  vkpp::ptr<vkpp::pipeline_layout> m_beam_pipeline_layout;

  vkpp::ptr<vkpp::render_pass> m_beam_render_pass;
  vkpp::ptr<vkpp::graphics_pipeline> m_beam_graphics_pipeline;
  vkpp::ptr<vkpp::graphics_pipeline> m_main_graphics_pipeline;

  struct frame_resource_t {
    vkpp::ptr<vkpp::image> m_beam_image;
    vkpp::ptr<vkpp::image_view> m_beam_image_view;
    vkpp::ptr<vkpp::framebuffer> m_beam_framebuffer;
    vkpp::ptr<vkpp::sampler> m_beam_sampler;
    vkpp::ptr<vkpp::descriptor_set> m_descriptor_set;
  };

  std::vector<frame_resource_t> m_frame_resources;

  void create_descriptor_pool(const vkpp::ptr<vkpp::device>& device, uint32_t frame_count);
  void create_layouts(const vkpp::ptr<vkpp::device>& device);
  void create_beam_render_pass(const vkpp::ptr<vkpp::device>& device);
  void create_frame_resources(const vkpp::ptr<vkpp::device>& device, uint32_t frame_count);
  void create_main_graphics_pipeline(const vkpp::ptr<vkpp::render_pass>& render_pass, uint32_t subpass);
  void create_beam_graphics_pipeline(const vkpp::ptr<vkpp::device>& device);

public:
  bool m_beam_enable{false};
  static std::shared_ptr<octree_tracer_vulkan> create(const std::shared_ptr<octree_storage>& octree, const std::shared_ptr<camera_base>& camera, const std::shared_ptr<vkpp::render_pass>& render_pass, uint32_t subpass, uint32_t frame_count);

  void resize(uint32_t width, uint32_t height);
  void cmd_beam_render_pass(const vkpp::ptr<vkpp::command_buffer>& command_buffer, uint32_t current_frame) const;
  void cmd_draw_pipeline(const vkpp::ptr<vkpp::command_buffer>& command_buffer, uint32_t current_frame) const;

  void initialize() override;
  void render() override;

  vkpp::ptr<octree_storage> get_octree() { return m_octree_ptr; }
  int& get_view_ref() { return m_viewtype; }
};