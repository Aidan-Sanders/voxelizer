#include "renderer_opengl.hpp"
#include "../shader_src.hpp"

#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_glfw.h>
#include <imgui_internal.h>

void renderer_opengl::uniform_locations_t::cache(GLuint shader_handle, bool isBeam) 
{
  m_is_beam = isBeam;

  uWidth            = glGetUniformLocation(shader_handle, "uWidth");
  uHeight           = glGetUniformLocation(shader_handle, "uHeight");
  uMaxLevel         = glGetUniformLocation(shader_handle, "uMaxLevel");
  uProjectionFactor = glGetUniformLocation(shader_handle, "uProjFactor");
  if (!m_is_beam)
  {
    uBeamEnable     = glGetUniformLocation(shader_handle, "uBeamEnable");
    uViewType       = glGetUniformLocation(shader_handle, "uViewType");
  }
  else 
  {
    uBeamSize      = glGetUniformLocation(shader_handle, "uBeamSize");
  }
}

void renderer_opengl::uniform_locations_t::set(int width, int height, int maxLevel, 
                              float projFactor, bool beam_enable, 
                              int current_viewer_type) 
{
  glUniform1ui(uWidth, static_cast<GLuint>(width));
  glUniform1ui(uHeight, static_cast<GLuint>(height));
  glUniform1ui(uMaxLevel, static_cast<GLuint>(maxLevel));
  glUniform1f(uProjectionFactor, projFactor);
  if (!m_is_beam)
  {
    glUniform1i(uBeamEnable, beam_enable ? 1 : 0);
    glUniform1i(uViewType, current_viewer_type);
  } 
  else 
  {
    glUniform1ui(uBeamSize, k_beam_size);
  }
}

renderer_opengl::~renderer_opengl() 
{
  glDeleteBuffers(1, &m_ssbo);
  glDeleteTextures(1, &m_beam_tex);
  glDeleteFramebuffers(1, &m_framebuffer);
  std::cout << "[OpenGL] Cleanup\n";
}

bool renderer_opengl::initialize(glfw::window& wnd) 
{
  glfw::make_context_current(wnd);
  glfw::swap_interval(0);

  // Load OpenGL
  if (!gladLoadGL(glfwGetProcAddress)) 
  {
    std::cout << "[OpenGL] Failed to initialize GLAD" << std::endl;
    return false;
  }

  // Print GPU info
  std::cout << "OpenGL Version:   " << glGetString(GL_VERSION) << std::endl;
  std::cout << "GLSL Version:     " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;
  std::cout << "Vendor:           " << glGetString(GL_VENDOR) << std::endl;
  std::cout << "Renderer (GPU):   " << glGetString(GL_RENDERER) << std::endl;
  std::cout << std::endl;

  // Load ImGui
  ImGui::CreateContext();
  ImGui_ImplGlfw_InitForOpenGL(wnd, true);
  ImGui_ImplOpenGL3_Init("#version 430");
  ImGui::StyleColorsDark();

  // Get width and height
  std::tuple<int, int> framebuffer_size = wnd.get_framebuffer_size();
  m_width = std::get<0>(framebuffer_size);
  m_height = std::get<1>(framebuffer_size);

  // Load our shader programs
  //m_program.load_from_files("../shader/vert.glsl", "../shader/trace.frag");
  //m_beam_program.load_from_files("../shader/vert.glsl", "../shader/trace_beam.frag");

  m_program.load_from_strings(VERTEX_SRC, FRAGMENT_SRC);
  m_beam_program.load_from_strings(VERTEX_SRC, BEAM_FRAG_SRC);

  // Create and fill SSBO for SVDAG
  glGenBuffers(1, &m_ssbo);
  glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_ssbo);
  glBufferData(GL_SHADER_STORAGE_BUFFER,
                m_ussvdag.data_ref().size() * sizeof(uint32_t),
                m_ussvdag.data_ref().data(),
              GL_DYNAMIC_DRAW);
  glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    
  // Set Octree Depth
  m_depth = m_ussvdag.level_count();
  m_beam_depth = m_ussvdag.level_count() - 1;

  // Create Beam Optimization
  int mip_levels = 1 + static_cast<int>(std::floor(std::log2(std::max(get_beam_size(m_width), get_beam_size(m_height)))));
  glCreateTextures(GL_TEXTURE_2D, 1, &m_beam_tex);
  glTextureStorage2D(m_beam_tex,
                    mip_levels,
                    GL_R32F,
                    get_beam_size(m_width),
                    get_beam_size(m_height));

  glTextureParameteri(m_beam_tex, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTextureParameteri(m_beam_tex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTextureParameteri(m_beam_tex, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTextureParameteri(m_beam_tex, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  // Create framebuffer for beam pass
  glGenFramebuffers(1, &m_framebuffer);
  glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_beam_tex, 0);
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) 
  {
    std::cerr << "Framebuffer is not complete!" << std::endl;
    return false;
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);

  // Create camera
  m_camera = std::make_shared<camera_opengl>();

  m_octree_tracer = std::make_shared<octree_tracer_opengl>();
  m_octree_tracer->initialize();

  m_frag_uniforms.cache(m_program.get_handle(), false);
  m_beam_uniforms.cache(m_beam_program.get_handle(), true);

  std::cout << "initialized" << std::endl;

  return true;
}

void renderer_opengl::recreate_textures(GLuint& beam_tex, GLuint& framebuffer, int width, int height) 
{
  // Delete previous texture and framebuffer if they exist
  if (beam_tex != 0) {
    glDeleteTextures(1, &beam_tex);
    beam_tex = 0;
  }

  if (framebuffer != 0) {
    glDeleteFramebuffers(1, &framebuffer);
    framebuffer = 0;
  }

  // Calculate beam dimensions
  int beam_width  = get_beam_size(width);
  int beam_height = get_beam_size(height);

  // Calculate number of mip levels
  int mip_levels = 1 + static_cast<int>(std::floor(std::log2(std::max(beam_width, beam_height))));

  // Create texture with mipmaps
  glCreateTextures(GL_TEXTURE_2D, 1, &beam_tex);
  glTextureStorage2D(beam_tex, mip_levels, GL_R32F, beam_width, beam_height);

  // Set filtering and wrapping
  glTextureParameteri(beam_tex, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTextureParameteri(beam_tex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTextureParameteri(beam_tex, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTextureParameteri(beam_tex, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  // Create framebuffer and attach the beam texture
  glGenFramebuffers(1, &framebuffer);
  glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, beam_tex, 0);

  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    std::cerr << "Beam framebuffer is not complete!" << std::endl;
    std::exit(EXIT_FAILURE);
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void renderer_opengl::render(glfw::window& wnd, const float& delta) 
{
  static const char* viewer_type_names[VIEWER_TYPE_COUNT] = {
    "Iterations",
    "Position",
    "Attributes",
    "Normals"
  };
  
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();

  m_camera->drag_control(wnd, delta);
  ImGui::Begin("Settings");

  ImGui::SliderInt("Max Level", &m_depth, 0, m_ussvdag.level_count());
  ImGui::SliderInt("Max Beam Level", &m_beam_depth, 0, m_ussvdag.level_count());

  ImGui::Text("FPS: %.1f", 1.0f / delta);
  //ImGui::Text("GPU Render Time: %.3f ms", ms);

  ImGui::Checkbox("Enable Beam", &m_beam_enable);

  ImGui::SliderFloat("Projection Factor Scale", &m_projection_factor_scale, 0.01f, 10.0f, "%.3f", ImGuiSliderFlags_Logarithmic);
  ImGui::SliderFloat("Projection Factor Bias", &m_projection_factor_bias, -10.0f, 10.0f, "%.3f");

  ImGui::Combo("Viewer Type", &m_current_view_type, viewer_type_names, IM_ARRAYSIZE(viewer_type_names));

  ImGui::End();

  // Get Aspect Ratio
  std::tuple<int, int> framebuffer_size = wnd.get_framebuffer_size();
  m_width = std::get<0>(framebuffer_size);
  m_height = std::get<1>(framebuffer_size);

  glViewport(0, 0, m_width, m_height);
  glClearColor(0.1f, 0.0f, 0.2f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glDisable(GL_DEPTH_TEST);

  float aspect_ratio = static_cast<float>(m_width) / m_height;
  m_camera->set_aspect_ratio(aspect_ratio);

  // Recreate Textures
  if (m_width != m_prev_width || m_height != m_prev_height) {
    recreate_textures(m_beam_tex, m_framebuffer, m_width, m_height);
    m_prev_width = m_width;
    m_prev_height = m_height;
  }

  // Projection Factor
  float inv_2tan_half_fov = 1.0f / (2.0f * glm::tan(0.5f * m_camera->fov()));
  float screen_divisor = 1.0f;
  float screen_tolerance = 1.0f / (float(m_height) / screen_divisor);
  m_projection_factor = inv_2tan_half_fov / screen_tolerance * m_projection_factor_scale + m_projection_factor_bias;

  if (m_beam_enable)
  {
    glViewport(0, 0, m_width, m_height);
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
    m_beam_program.use();
    m_beam_uniforms.set( m_width, m_height, m_beam_depth, m_projection_factor, m_beam_enable, m_current_view_type );
    m_octree_tracer->render();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glGenerateTextureMipmap(m_beam_tex);
  }
  
  // Restore main viewport
  glViewport(0, 0, m_width, m_height);
  glBindTextureUnit(2, m_beam_tex); 

  // Final render pass
  m_program.use();
  m_camera->upload_uniforms(); // binding 0
  glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_ssbo); // binding 1
  m_frag_uniforms.set( m_width, m_height, m_depth, m_projection_factor, m_beam_enable, m_current_view_type );

  // render Quad
  m_octree_tracer->render();

  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

  wnd.swap_buffers();
}
