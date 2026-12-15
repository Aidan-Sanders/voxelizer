#include <iostream>
#include <GLFW/glfw3.h>

#include <vkpp/glfw_helper.hpp>
#include <vkpp/frame_manager.hpp>
#include <vkpp/imgui_helper.hpp>
#include <vkpp/imgui_renderer.hpp>
#include <vkpp/instance.hpp>
#include <vkpp/queue.hpp>

constexpr uint32_t kFrameCount = 3;

int main() {
  GLFWwindow *window = vkpp::glfw_create_window("Test", 640, 480, true);
  {
    vkpp::ptr<vkpp::device> device;
    vkpp::ptr<vkpp::queue> generic_queue;
    vkpp::ptr<vkpp::present_queue> present_queue;
    {
      auto instance        = vkpp::instance::create_with_glfw_extensions();
      auto surface         = vkpp::surface::create(instance, window);
      auto physical_device = vkpp::physical_device::fetch(instance)[0];
      device = vkpp::device::create(
        physical_device, vkpp::generic_present_queue_selector{&generic_queue, surface, &present_queue},
        physical_device->get_default_features(), {VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_SWAPCHAIN_EXTENSION_NAME}
      );
    }
  
    auto frame_manager = vkpp::frame_manager::create(generic_queue, present_queue, false, kFrameCount);
    
    vkpp::ptr<vkpp::render_pass> render_pass;
    {
      vkpp::render_pass_state state{2, 1};
      state.register_attachment(0, "color_attachment", frame_manager->get_swapchain()->get_image_format(), VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE);
      state.register_subpass(0, "color_pass").add_default_color_attachment("color_attachment", nullptr);
      state.register_subpass(1, "gui_pass").add_default_color_attachment("color_attachment", "color_pass");
      render_pass = vkpp::render_pass::create(device, state);
    }
    const auto command_pool = vkpp::command_pool::create(generic_queue);
    
    vkpp::imgui_init(window, command_pool);
    auto imgui_renderer = vkpp::imgui_renderer::create(render_pass, 1, kFrameCount);

    auto framebuffer = vkpp::imageless_framebuffer::create(render_pass, {frame_manager->get_swapchain_image_views()[0]});
    frame_manager->set_resize_func([&framebuffer, &render_pass, &frame_manager](const VkExtent2D &) 
    {
      framebuffer = vkpp::imageless_framebuffer::create(render_pass, {frame_manager->get_swapchain_image_views()[0]});
    });

    while (!glfwWindowShouldClose(window)) 
    {
      glfwPollEvents();

      vkpp::imgui_new_frame();
		  ImGui::Begin("Test");
		  ImGui::Text("%f", ImGui::GetIO().Framerate);
		  ImGui::End();
		  ImGui::Render();

      if (frame_manager->new_frame()) 
      {
        uint32_t image_index = frame_manager->get_current_image_index();
        uint32_t current_frame = frame_manager->get_current_frame();
        const auto &command_buffer = frame_manager->get_current_command_buffer();
      
        command_buffer->begin();
        command_buffer->cmd_begin_render_pass(render_pass, {framebuffer}, {frame_manager->get_current_swapchain_image_view()}, {{{0.5f, 0.5f, 0.5f, 1.0f}}});
        command_buffer->cmd_next_subpass();
        imgui_renderer->cmd_draw_pipeline(command_buffer, current_frame);
        command_buffer->cmd_end_render_pass();
  
        command_buffer->end();
        frame_manager->render();
      }
    }
    frame_manager->wait_idle();
  }
  glfwTerminate();
  return 0;
}
