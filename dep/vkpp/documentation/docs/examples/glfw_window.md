# Creating a Window with vkpp

This guide explains how to create a window using the vkpp library, along with setting up a Vulkan instance, device, and rendering with ImGui and GLFW.

## Prerequisites

Make sure you have the following set up before proceeding:

- C++ development environment with support for C++20 or later.
- GLFW installed for window management.
- ImGui installed for UI
- vkpp library integrated into your project.

## Example Code

Below is a complete example of creating a window with VKPP, setting up Vulkan, and rendering a simple ImGui interface:

```cpp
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
    // Create a GLFW window
    GLFWwindow *window = vkpp::glfw_create_window("Test", 640, 480, true);

    vkpp::ptr<vkpp::device> device;
    vkpp::ptr<vkpp::queue> generic_queue;
    vkpp::ptr<vkpp::present_queue> present_queue;
    
    {
        // Create Vulkan instance with GLFW extensions
        auto instance = vkpp::instance::create_with_glfw_extensions();
        auto surface = vkpp::surface::create(instance, window);
        auto physical_device = vkpp::physical_device::fetch(instance)[0];

        // Create Vulkan device
        device = vkpp::device::create(
            physical_device, vkpp::generic_present_queue_selector{&generic_queue, surface, &present_queue},
            physical_device->get_default_features(), {VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_SWAPCHAIN_EXTENSION_NAME}
        );
    }

    // Create a frame manager for handling swap chain images
    auto frame_manager = vkpp::frame_manager::create(generic_queue, present_queue, false, kFrameCount);

    vkpp::ptr<vkpp::render_pass> render_pass;
    
    {
        // Configure and create a render pass
        vkpp::render_pass_state state{2, 1};
        state.register_attachment(0, "color_attachment", frame_manager->get_swapchain()->get_image_format(), 
                                  VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, 
                                  VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, 
                                  VK_ATTACHMENT_STORE_OP_STORE);
        state.register_subpass(0, "color_pass").add_default_color_attachment("color_attachment", nullptr);
        state.register_subpass(1, "gui_pass").add_default_color_attachment("color_attachment", "color_pass");
        render_pass = vkpp::render_pass::create(device, state);
    }
    
    // Create a command pool
    const auto command_pool = vkpp::command_pool::create(generic_queue);
    vkpp::imgui_init(window, command_pool);
    
    // Create an ImGui renderer
    auto imgui_renderer = vkpp::imgui_renderer::create(render_pass, 1, kFrameCount);

    // Create an imageless framebuffer
    auto framebuffer = vkpp::imageless_framebuffer::create(render_pass, {frame_manager->get_swapchain_image_views()[0]});
    frame_manager->set_resize_func([&framebuffer, &render_pass, &frame_manager](const VkExtent2D &) 
    {
        framebuffer = vkpp::imageless_framebuffer::create(render_pass, {frame_manager->get_swapchain_image_views()[0]});
    });

    // Main loop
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
            command_buffer->cmd_begin_render_pass(render_pass, {framebuffer}, 
                                                   {frame_manager->get_current_swapchain_image_view()}, 
                                                   {{{0.5f, 0.5f, 0.5f, 1.0f}}});
            command_buffer->cmd_next_subpass();
            imgui_renderer->cmd_draw_pipeline(command_buffer, current_frame);
            command_buffer->cmd_end_render_pass();

            command_buffer->end();
            frame_manager->render();
        }
    }

    frame_manager->wait_idle();
    glfwTerminate();
    return 0;
}
```

Explanation

1. **Creating a Window**:
    - A GLFW window is created using `vkpp::glfw_create_window`.
2. **Vulkan Instance and Device**:
    - A Vulkan instance is created with the necessary GLFW extensions.
    - A surface is created for rendering.
    - A physical device is selected, and a Vulkan logical device is created.
3. **Frame Management**:
    - The frame_manager is initialized to manage frame rendering and synchronization.
4. **Render Pass**:
    - A render pass is created with color attachments and subpasses.
5. **Command Pool and ImGui**:
    - A command pool is created for submitting commands to the GPU.
    - ImGui is initialized for rendering UI elements.
6. **Main Rendering Loop**:
    - The main loop polls for events, updates ImGui frames, and submits rendering commands.
    - It handles frame synchronization and rendering to the swap chain.
7. **Cleanup**:
    - Resources are cleaned up and the GLFW window is terminated upon exiting the loop.