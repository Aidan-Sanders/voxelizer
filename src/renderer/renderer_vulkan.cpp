#include "renderer_vulkan.hpp"

#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_glfw.h>
#include <imgui_internal.h>

renderer_vulkan::~renderer_vulkan() 
{
  m_frame_manager->wait_idle();
  ImGui_ImplGlfw_Shutdown();
  std::cout << "[Vulkan] Cleanup\n";
}

void renderer_vulkan::resize() 
{
  std::cout << "resized" << std::endl;
  for (uint32_t i = 0; i < m_frame_manager->get_swapchain()->get_image_count(); ++i) {
    m_framebuffers[i] = vkpp::framebuffer::create(m_render_pass, m_frame_manager->get_swapchain_image_views()[i]);
  }
  VkExtent2D extent = m_frame_manager->get_swapchain()->get_extent();
  auto vulkan_tracer = std::dynamic_pointer_cast<octree_tracer_vulkan>(m_octree_tracer);
  if (vulkan_tracer)
    vulkan_tracer->resize(extent.width, extent.height);
  else
    std::cerr << "[Vulkan] Failed to cast tracer to octree_tracer_vulkan for beam render pass\n";
    
  std::cout << "resized: " << extent.width << " : " << extent.height << std::endl;
  m_camera->set_aspect_ratio(extent.width / float(extent.height));
}

bool renderer_vulkan::initialize(glfw::window& wnd) 
{
  {
    auto instance        = vkpp::instance::create_with_glfw_extensions();
    auto surface         = vkpp::surface::create(instance, wnd);
    auto physical_device = vkpp::physical_device::fetch(instance)[0];
    m_device = vkpp::device::create(
      physical_device, vkpp::generic_present_queue_selector{&m_generic_queue, surface, &m_present_queue},
      physical_device->get_default_features(), {VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_SWAPCHAIN_EXTENSION_NAME}
    );
  }

  m_frame_manager = vkpp::frame_manager::create(m_generic_queue, m_present_queue, false, k_frame_count);
  
  {
    vkpp::render_pass_state state{2, 1};
    state.register_attachment(0, "color_attachment", m_frame_manager->get_swapchain()->get_image_format(), VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE);
    state.register_subpass(0, "color_pass").add_default_color_attachment("color_attachment", nullptr);
    state.register_subpass(1, "gui_pass").add_default_color_attachment("color_attachment", "color_pass");
    m_render_pass = vkpp::render_pass::create(m_device, state);
  }

  m_command_pool = vkpp::command_pool::create(m_generic_queue);
    
  vkpp::imgui_init(wnd, m_command_pool);
  m_imgui_renderer = vkpp::imgui_renderer::create(m_render_pass, 1, k_frame_count);

  m_framebuffers.resize(m_frame_manager->get_swapchain()->get_image_count());
  for (uint32_t i = 0; i < m_frame_manager->get_swapchain()->get_image_count(); ++i) {
    m_framebuffers[i] = vkpp::framebuffer::create(m_render_pass, m_frame_manager->get_swapchain_image_views()[i]);
  }

  m_frame_manager->set_resize_func([this](const VkExtent2D &) 
  {
    resize();      
  });

  // Set Octree Depth
  m_depth = m_ussvdag.level_count();
  m_beam_depth = m_ussvdag.level_count() - 1;
    
  // Get width and height
  std::tuple<int, int> framebuffer_size = wnd.get_framebuffer_size();
  m_width = std::get<0>(framebuffer_size);
  m_height = std::get<1>(framebuffer_size);

  // Create Camera
  m_camera = camera_vulkan::create(m_device, k_frame_count);

  m_octree = octree_storage::create(m_device);
  m_octree->upload(m_command_pool, m_ussvdag);

  // === Octree Tracer ===
  m_octree_tracer = octree_tracer_vulkan::create(
    m_octree,
    m_camera,
    m_render_pass,
    /*subpass*/ 0,
    k_frame_count
  );

  return true;
}
  
void renderer_vulkan::render(glfw::window& wnd, const float& delta) 
{
  auto vulkan_tracer = std::dynamic_pointer_cast<octree_tracer_vulkan>(m_octree_tracer);

  static const char* viewer_type_names[VIEWER_TYPE_COUNT] = {
    "Iterations",
    "Position",
    "Attributes",
    "Normals"
  };

  vkpp::imgui_new_frame();
    
  m_camera->drag_control(wnd, delta);

  ImGui::Begin("Settings");

  ImGui::SliderInt("Max Level", &vulkan_tracer->get_octree()->get_level_ref(), 0, m_ussvdag.level_count());
  ImGui::SliderInt("Max Beam Level", &m_beam_depth, 0, m_ussvdag.level_count());

  ImGui::Text("FPS: %.1f", 1.0f / delta);
  //ImGui::Text("GPU Render Time: %.3f ms", ms);

  ImGui::Checkbox("Enable Beam", &vulkan_tracer->m_beam_enable);

  ImGui::SliderFloat("Projection Factor Scale", &m_projection_factor_scale, 0.01f, 10.0f, "%.3f", ImGuiSliderFlags_Logarithmic);
  ImGui::SliderFloat("Projection Factor Bias", &m_projection_factor_bias, -10.0f, 10.0f, "%.3f");

  ImGui::Combo("Viewer Type", &vulkan_tracer->get_view_ref(), viewer_type_names, IM_ARRAYSIZE(viewer_type_names));

  ImGui::End();

  ImGui::Render();

  if (m_frame_manager->new_frame()) 
  {
    uint32_t image_index = m_frame_manager->get_current_image_index();
    uint32_t current_frame = m_frame_manager->get_current_frame();
    const auto &command_buffer = m_frame_manager->get_current_command_buffer();
      
    auto camera = std::dynamic_pointer_cast<camera_vulkan>(m_camera);
    if (camera)
      camera->update_frame_uniform_buffer(current_frame);
    else
      std::cerr << "[Vulkan] Failed to cast tracer to camera\n";

    command_buffer->begin();
    if (!m_octree->empty())
    {
      // Try to downcast to octree_tracer_vulkan
     // auto vulkan_tracer = std::dynamic_pointer_cast<octree_tracer_vulkan>(m_octree_tracer);
      if (vulkan_tracer)
        vulkan_tracer->cmd_beam_render_pass(command_buffer, current_frame);
      else
        std::cerr << "[Vulkan] Failed to cast tracer to octree_tracer_vulkan for beam render pass\n";
    }

    command_buffer->cmd_begin_render_pass(m_render_pass, m_framebuffers[image_index], {{{0.0f, 0.0f, 0.0f, 1.0f}}});
      
    if (!m_octree->empty())
    {
      auto vulkan_tracer = std::dynamic_pointer_cast<octree_tracer_vulkan>(m_octree_tracer);
      if (vulkan_tracer)
        vulkan_tracer->cmd_draw_pipeline(command_buffer, current_frame);
      else
        std::cerr << "[Vulkan] Failed to cast tracer to octree_tracer_vulkan for draw pipeline\n";
    }
      
    command_buffer->cmd_next_subpass();
    m_imgui_renderer->cmd_draw_pipeline(command_buffer, current_frame);
    command_buffer->cmd_end_render_pass();
  
    command_buffer->end();
    m_frame_manager->render();
  }
}