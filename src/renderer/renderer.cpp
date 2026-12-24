#include "renderer.hpp"

//#include "oasis/octree.hpp"
//#include "oasis/octree_node.hpp"

bool renderer::initialize(const std::string& filename, glfw::window& wnd, backend_type type, int levels, int step_level) 
  {
    m_type = type;

    if (type == backend_type::Vulkan) 
    {
      backend = std::make_unique<renderer_vulkan>();
    } 
    else 
    {
      backend = std::make_unique<renderer_opengl>();
    }

    // Extensions for model loading
    static const std::unordered_set<std::string> model_exts = {
        ".obj"
    };

    const std::string ext = std::filesystem::path(filename).extension().string();

    if (ext.empty())
        return false;

    // Lowercase extension
    std::string lower_ext;
    lower_ext.reserve(ext.size());
    for (char c : ext)
        lower_ext.push_back(std::tolower(c));

    const bool is_model_file = (model_exts.find(lower_ext) != model_exts.end());

    if (is_model_file)
    {
      // Load 3D model using Assimp
      scene_loader loader;
      if (!loader.load(filename)) {
        std::cerr << "Failed to load scene: " << filename << "\n";
        return false;
      }

      const auto& scene = loader.m_scene;

      std::cout << "Scene loaded successfully.\n"
                << "Vertices: "   << scene.m_vertices.size() << "\n"
                << "Triangles: "  << scene.m_indexed_tri.size() << "\n"
                << "Materials: "  << scene.m_materials.size() << "\n"
                << "Animations: " << scene.m_animations.size() << "\n";

      octree_builder builder(loader.m_scene);
      if (step_level == 0) {
        builder.build_svo(levels, false, std::nullopt, true);
        builder.to_dag();
      } else {
        builder.build_dag(levels, step_level, true);
      }

      builder.propagate_yuv();

      builder.initialize_children_levels();
      builder.to_sdag(false, false);
      
      backend->m_ussvdag.encode(builder.data());
      backend->m_ussvdag.serialize("model.ussvdag");

      // Log USSVDAG statistics
      std::cout << "\nUSSVDAG Stats:\n"
                << "Levels: " << backend->m_ussvdag.level_count() << "\n"
                << "Voxels: " << backend->m_ussvdag.voxel_count() << "\n"
                << "Nodes:  " << backend->m_ussvdag.node_count() << "\n"
                << "Leaves: " << backend->m_ussvdag.leaf_count() << "\n";
    }
    
    //if (!backend->m_ussvdag.load(filename))
    //{
    //  std::cerr << "Failed to load sparse voxel octree: " << filename << std::endl;
    //  return false;
    //}

    backend->initialize(wnd);

    wnd.framebuffer_size_event.set_callback([&](glfw::window& wnd, int width, int height) 
    {
      std::cout << "framebuffer event" << std::endl;
      if (current_type() == backend_type::Vulkan) 
      {
        auto *vulkan_backend = static_cast<renderer_vulkan *>(backend.get());
        vulkan_backend->m_frame_manager->resize();
      }
    });

    return true;
  }