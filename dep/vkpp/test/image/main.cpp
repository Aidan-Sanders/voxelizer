// Standard Library
#include <algorithm>    // std::upper_bound
#include <cctype>       // std::tolower
#include <cstdlib>      // free(), EXIT_SUCCESS, EXIT_FAILURE
#include <cstring>      // std::memcpy, std::strcmp, etc.
#include <filesystem>
#include <fstream>      // std::ifstream
#include <iostream>     // std::cout, std::cerr
#include <memory>       // std::shared_ptr, std::unique_ptr
#include <string>       // std::string

// Third-Party Libraries
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <GLFW/glfw3.h>

// vkpp Framework
#include <vkpp/glfw_helper.hpp>
#include <vkpp/frame_manager.hpp>
#include <vkpp/imgui_helper.hpp>
#include <vkpp/imgui_renderer.hpp>
#include <vkpp/instance.hpp>
#include <vkpp/queue.hpp>
#include <vkpp/shader_module.hpp>

// Constants
constexpr uint32_t kFrameCount = 3;

struct gif_t 
{
  std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels{nullptr, &stbi_image_free};
  std::unique_ptr<int, decltype(&free)> delays{nullptr, &free};

  int width = 0;
  int height = 0;
  int frames = 0;
  int bpp = 0;

  gif_t() = default;

  gif_t(stbi_uc* px, int* dly, int w, int h, int f, int b)
    : pixels(px, &stbi_image_free)
    , delays(dly, &free)
    , width(w)
    , height(h)
    , frames(f)
    , bpp(b)
  {}

  // Delete copy constructors
  gif_t(const gif_t&) = delete;
  gif_t& operator=(const gif_t&) = delete;

  // Allow move
  gif_t(gif_t&&) noexcept = default;
  gif_t& operator=(gif_t&&) noexcept = default;

  explicit operator bool() const noexcept {
    return pixels != nullptr && delays != nullptr && width > 0 && height > 0 && frames > 0;
  }
};

std::vector<uint8_t> read_file_binary(const std::string& path) 
{
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file) 
    throw std::runtime_error("Failed to open GIF file");

  auto size = file.tellg();
  if (size <= 0)
    throw std::runtime_error("File is empty or error in reading size");

  std::vector<uint8_t> buffer(static_cast<size_t>(size));

  file.seekg(0, std::ios::beg);
  if (!file.read(reinterpret_cast<char*>(buffer.data()), size)) 
    throw std::runtime_error("Failed to read GIF file");

  return buffer;
}

gif_t load_gif(const std::string& path, bool flip = false) 
{
  std::vector<uint8_t> buffer = read_file_binary(path);

  int* delays_ptr = nullptr;  // raw pointer for delays
  int width = 0, height = 0, frames = 0, bpp = 0;

  stbi_set_flip_vertically_on_load(flip);

  // Load the GIF, getting raw pixels and raw delays pointers
  stbi_uc* pixels_ptr = stbi_load_gif_from_memory(
      buffer.data(),
      static_cast<int>(buffer.size()),
      &delays_ptr,
      &width,
      &height,
      &frames,
      &bpp,
      0
  );

  if (!pixels_ptr || frames <= 0 || width <= 0 || height <= 0) 
  {
    // stbi_load_gif_from_memory allocates delays_ptr on success, so free it if loading failed
    if (delays_ptr) 
    {
      free(delays_ptr);
    }
    throw std::runtime_error("Failed to load GIF image!");
  }

  // Construct gif_t with ownership of raw pointers and metadata
  return gif_t(pixels_ptr, delays_ptr, width, height, frames, bpp);
}

bool is_gif(const std::filesystem::path& path) 
{
  auto ext = path.extension().string();
  std::transform(ext.begin(), ext.end(), ext.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  return ext == ".gif";
}

void print_usage(const char* program_name) 
{
  std::cout << "Usage:\n"
            << "  " << program_name << " <path/to/image.gif>\n\n"
            << "Example:\n"
            << "  " << program_name << " assets/animated_logo.gif\n";
}

int main(int argc, char** argv) 
{
  if (argc <= 1) 
  {
    std::cerr << "No GIF file specified.\n\n";
    print_usage(argv[0]);
    return EXIT_FAILURE;
  }

  std::filesystem::path gif_path = argv[1];

  if (!std::filesystem::exists(gif_path)) 
  {
    std::cerr << "File does not exist: " << gif_path << "\n";
    return EXIT_FAILURE;
  }

  if (!is_gif(gif_path))
   {
    std::cerr << "Not a .gif file: " << gif_path << "\n";
    return EXIT_FAILURE;
  }

  gif_t gif = load_gif(gif_path.string().c_str());
  if (!gif) 
  {
    std::cerr << "Failed to load GIF from: " << gif_path << "\n";
    return EXIT_FAILURE;
  }

  std::cout << "Successfully loaded GIF!\n"
            << "  Path   : " << gif_path << "\n"
            << "  Frames : " << gif.frames << "\n"
            << "  Size   : " << gif.width << " x " << gif.height << "\n";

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
      state.register_subpass(0, "color_pass").add_default_color_attachment("color_attachment", "color_pass");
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

    // Create Descriptor Pool
    auto descriptor_pool = vkpp::descriptor_pool::create(device, kFrameCount, 
    {
      {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kFrameCount}
    });

    // Create Descriptor Set Layout
    std::shared_ptr<vkpp::descriptor_set_layout> descriptor_set_layout;
    {
      VkDescriptorSetLayoutBinding image_binding = {};
      image_binding.binding         = 0;
      image_binding.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
      image_binding.descriptorCount = 1;
      image_binding.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

      descriptor_set_layout = vkpp::descriptor_set_layout::create(device, {
        image_binding
      });
    }
    
    auto main_pipeline_layout = vkpp::pipeline_layout::create(device, { descriptor_set_layout }, {{VK_SHADER_STAGE_FRAGMENT_BIT, 0, 6 * sizeof(uint32_t) + 4 * sizeof(float)}});

    // Load Image
    VkDeviceSize frame_size = gif.width * gif.height * 4;
    VkDeviceSize total_size = frame_size * gif.frames;
    
    auto staging_buffer = vkpp::buffer::create(device, total_size,
      VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
      VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_AUTO
    );

    std::memcpy(staging_buffer->get_mapped_data(), gif.pixels.get(), total_size);

    auto image = vkpp::image::create_texture_2d_array(
      device,
      { static_cast<uint32_t>(gif.width), static_cast<uint32_t>(gif.height) },
      gif.frames,
      1,
      VK_FORMAT_R8G8B8A8_UNORM,
      VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT
    );

    auto command_buffer = vkpp::command_buffer::create(command_pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY);
    command_buffer->begin();

    // Transition image layout for all array layers
    command_buffer->cmd_pipeline_barrier(
      VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
      {}, {}, {
        image->get_memory_barrier(
          { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, static_cast<uint32_t>(gif.frames) },
          0, VK_ACCESS_TRANSFER_WRITE_BIT,
          VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
      }
    );

    // Copy each frame into the appropriate array layer
    std::vector<VkBufferImageCopy> copy_regions;
    for (int i = 0; i < gif.frames; ++i) {
      VkBufferImageCopy region{};
      region.bufferOffset = static_cast<VkDeviceSize>(i) * frame_size;
      region.imageSubresource = {
        VK_IMAGE_ASPECT_COLOR_BIT, 0, static_cast<uint32_t>(i), 1
      };
      region.imageOffset = {0, 0, 0};
      region.imageExtent = {
        static_cast<uint32_t>(gif.width),
        static_cast<uint32_t>(gif.height),
        1
      };
      copy_regions.push_back(region);
    }
    command_buffer->cmd_copy(staging_buffer, image, copy_regions, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

    // Transition to shader read layout
    command_buffer->cmd_pipeline_barrier(
      VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
      {}, {}, {
        image->get_memory_barrier(
          { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, static_cast<uint32_t>(gif.frames) },
          VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
      }
    );

    command_buffer->end();
    auto fence = vkpp::fence::create(command_pool->get_device_ptr());
    command_buffer->submit(fence);
    fence->wait();

    auto image_view = vkpp::image_view::create(image, VK_IMAGE_VIEW_TYPE_2D_ARRAY);
    auto sampler = vkpp::sampler::create(device, VK_FILTER_NEAREST, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);

    std::vector<uint32_t> frame_delays(gif.frames);
    std::transform(
      gif.delays.get(), 
      gif.delays.get() + gif.frames,
      frame_delays.begin(),
      [](int delay) { return static_cast<uint32_t>(delay); }
    );
    
    struct frame_resource_t 
    {
      std::shared_ptr<vkpp::descriptor_set> descriptor_set;
    };

    std::vector<frame_resource_t> frame_resources(kFrameCount);
    for (auto& i : frame_resources) {
      i.descriptor_set = vkpp::descriptor_set::create(descriptor_pool, descriptor_set_layout);
      i.descriptor_set->update_combined_image_sampler(sampler, image_view, 1);
    }

    // Create Main Graphics Pipeline
    constexpr uint32_t k_quad_vert_spv[] = {
      #include "quad.vert.u32"
    };
    constexpr uint32_t k_quad_frag_spv[] = {
      #include "quad.frag.u32"
    };

    auto vert_shader_module = vkpp::shader_module::create(device, k_quad_vert_spv, sizeof(k_quad_vert_spv));
    auto frag_shader_module = vkpp::shader_module::create(device, k_quad_frag_spv, sizeof(k_quad_frag_spv));

    std::vector<VkPipelineShaderStageCreateInfo> shader_stages = {
      vert_shader_module->get_pipeline_shader_stage_create_info(VK_SHADER_STAGE_VERTEX_BIT),
      frag_shader_module->get_pipeline_shader_stage_create_info(VK_SHADER_STAGE_FRAGMENT_BIT)
    };

    vkpp::graphics_pipeline_state_t pipeline_state = {};
    pipeline_state.m_vertex_input_state.enable();
    pipeline_state.m_input_assembly_state.enable(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
    pipeline_state.m_viewport_state.enable(1, 1);
    pipeline_state.m_rasterization_state.initialize(VK_POLYGON_MODE_FILL, VK_FRONT_FACE_COUNTER_CLOCKWISE, VK_CULL_MODE_FRONT_BIT);
    pipeline_state.m_multisample_state.enable(VK_SAMPLE_COUNT_1_BIT);
    pipeline_state.m_color_blend_state.enable(1, VK_FALSE);
    pipeline_state.m_dynamic_state.enable({VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR});

    auto main_graphics_pipeline = vkpp::graphics_pipeline::create(
      main_pipeline_layout,
      render_pass,
      shader_stages,
      pipeline_state,
      0
    );

    std::vector<int> cumulative_delays;
    cumulative_delays.reserve(frame_delays.size());

    int total_duration = 0;
    for (int delay : frame_delays) {
      total_duration += delay;
      cumulative_delays.push_back(total_duration);
    }

    while (!glfwWindowShouldClose(window)) 
    {
      glfwPollEvents();

      int time_ms = static_cast<int>(glfwGetTime() * 1000.0);
      int looped_time = time_ms % total_duration;

      // Binary search to find the frame index
      auto it = std::upper_bound(cumulative_delays.begin(), cumulative_delays.end(), looped_time);
      uint32_t current_gif_frame = static_cast<uint32_t>(std::distance(cumulative_delays.begin(), it));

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

        const auto &cur = frame_resources[current_frame];
      
        command_buffer->begin();
        command_buffer->cmd_begin_render_pass(render_pass, {framebuffer}, 
          {frame_manager->get_current_swapchain_image_view()}, {{{0.5f, 0.5f, 0.5f, 1.0f}}});
        
        command_buffer->cmd_bind_pipeline(main_graphics_pipeline);
        command_buffer->cmd_bind_descriptor_sets({cur.descriptor_set}, main_graphics_pipeline);
        
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        uint32_t u_width = static_cast<uint32_t>(width);
        uint32_t u_height = static_cast<uint32_t>(height);
        
        VkRect2D scissor = {};
        scissor.extent = {u_width, u_height};
        command_buffer->cmd_set_scissor({scissor});

        VkViewport viewport = {};
        viewport.width = u_width;
        viewport.height = u_height;
        command_buffer->cmd_set_viewport({viewport});
        
        uint32_t uint_push_constants[] = {u_width, u_height, current_gif_frame};
        command_buffer->cmd_push_constants(main_pipeline_layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                                           sizeof(uint_push_constants), uint_push_constants);

        command_buffer->cmd_draw(3, 1, 0, 0);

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
  return EXIT_SUCCESS;
}
