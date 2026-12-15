//
// Copyright (c) 2023 REFUGE STUDIOS PTY LTD. All rights reserved.
//
// Redistribution and use in source and binary forms, with or without modification,
// are not permitted without the express permission of Refuge Studios Pty Ltd.
//
// This software and associated documentation files (the "Software") may only be
// used in connection with products or services provided by Refuge Studios Pty Ltd.
// Unauthorized use, reproduction, or distribution of this Software, or any portion
// of it, may result in severe civil and criminal penalties and will be prosecuted
// to the maximum extent possible under law.
//
// THE SOFTWARE IS PROVIDED "AS IS," WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
// PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL THE COPYRIGHT HOLDER
// OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY CLAIM, DAMAGES, OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT, OR OTHERWISE, ARISING FROM,
// OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
//
#include <GL/glew.h>
#include <glfw/glfw.hpp>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <iostream>

void cleanup_imgui()
{
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
}

template<typename Func>
void render_imgui(Func&& gui_render_func)
{
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();

  gui_render_func();

  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

  if(ImGui::GetIO().ConfigFlags 
    //& ImGuiConfigFlags_ViewportsEnable
    )
  {
    glfw::window& backup_current_context = glfw::get_current_context();
    //ImGui::UpdatePlatformWindows();
    //ImGui::RenderPlatformWindowsDefault();
    glfw::make_context_current(backup_current_context);
  }
}

void init_imgui(const glfw::window& wnd)
{
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

  //io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
  //io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

  ImGuiStyle& style = ImGui::GetStyle();
  style.WindowRounding = 0.0f;
  style.Colors[ImGuiCol_WindowBg].w = 1.0f;

  ImGui_ImplGlfw_InitForOpenGL(wnd, true);
  ImGui_ImplOpenGL3_Init();
}

int main()
{
  [[maybe_unused]] glfw::glfw_library library = glfw::init();

  glfw::window_hints hints;
#ifdef _WIN32
  // Windows compatibility
  hints.scale_to_monitor         = false;
  hints.samples                  = 4;
  hints.cli_api                  = glfw::client_api::opengl;
  hints.c_version_major          = 3;
  hints.c_version_minor          = 3;
  hints.gl_forward_compat        = true;
  hints.gl_debug_context         = true;
  hints.gl_profile               = glfw::opengl_profile::any;
#elif __APPLE__
  // Apple compatibility
  hints.scale_to_monitor         = false;
  hints.cli_api                  = glfw::client_api::opengl;
  hints.c_version_major          = 3;
  hints.c_version_minor          = 3;
  hints.gl_forward_compat        = true;
  hints.gl_debug_context         = true;
  hints.gl_profile               = glfw::opengl_profile::any;
  hints.cocoa_retina_framebuffer = false;
#elif __linux__
  // Linux compatibility
  hints.resizable                = true;
  hints.scale_to_monitor         = false;
  hints.samples                  = 0;
  hints.cli_api                  = glfw::client_api::opengl;
  hints.c_version_major          = 4;
  hints.c_version_minor          = 3;
  hints.gl_forward_compat        = true;
  hints.gl_debug_context         = true;
  hints.gl_profile               = glfw::opengl_profile::any;
  hints.cocoa_retina_framebuffer = false;
  hints.x11_class_name           = "";
  hints.x11_instance_name        = "";
#else
#error Unsupported operating system
#endif
  hints.apply();
  glfw::window wnd(800, 600, "GLFWPP ImGui integration example");

  glfw::make_context_current(wnd);
  if(glewInit() != GLEW_OK)
    throw std::runtime_error("Could not initialize GLEW");

  init_imgui(wnd);

  wnd.key_event.set_callback([](glfw::window&, glfw::key_code, int, glfw::key_state, glfw::modifier_key_bit) {
    std::cout << "hi";
  });

  while(!wnd.should_close())
  {
    glClear(GL_COLOR_BUFFER_BIT);

    render_imgui([]() {
      ImGui::ShowDemoWindow();
    });

    glfw::poll_events();
    wnd.swap_buffers();
  }

  cleanup_imgui();
}