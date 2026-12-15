#include "oasis/octree.hpp"

//#include <glm/glm.hpp>
#include <chrono>
#include <vector>
#include <fstream>
#include "oasis/test_tri_box.hpp"

#include <float.h> // DBL_MAX

#include <spdlog/spdlog.h>
#include <set>
#include <vector>
#include <cstdint>
#include <cstring>     // for memcpy
//#define STB_IMAGE_WRITE_IMPLEMENTATION
//#include "stb_image_write.h"



// VOX: Voxel struct
#pragma pack(push, 1)
struct voxel_t 
{ 
  uint8_t x, y, z, color_index;
};
#pragma pack(pop)

void write_vox_file(const char* filename,
                    const std::vector<voxel_t>& voxels,
                    int size_x, int size_y, int size_z,
                    std::vector<uint32_t>& palette)
{
    std::ofstream out(filename, std::ios::binary);
    if (!out) {
        throw std::runtime_error("Failed to open file for writing");
    }

    auto write_u32 = [&](uint32_t value) {
        out.write(reinterpret_cast<const char*>(&value), sizeof(uint32_t));
    };

    auto write_chunk = [&](const char* id, const std::vector<char>& content) {
        out.write(id, 4);
        write_u32(static_cast<uint32_t>(content.size())); // content size
        write_u32(0); // children size = 0
        out.write(content.data(), content.size());
    };

    // --- VOX header ---
    out.write("VOX ", 4);
    write_u32(150);

    // --- MAIN chunk header (placeholders) ---
    out.write("MAIN", 4);
    std::streampos main_chunk_pos = out.tellp();
    write_u32(0); // main chunk content size
    write_u32(0); // main chunk children size (to be patched)

    std::streampos children_start = out.tellp();

    // --- SIZE chunk ---
    {
        std::vector<char> size_data;
        int32_t dims[3] = { size_x, size_y, size_z };
        size_data.insert(size_data.end(),
                         reinterpret_cast<char*>(dims),
                         reinterpret_cast<char*>(dims) + sizeof(dims));
        write_chunk("SIZE", size_data);
    }

    // --- XYZI chunk ---
    {
        std::vector<char> xyzi_data;
        uint32_t num_voxels = static_cast<uint32_t>(voxels.size());
        xyzi_data.insert(xyzi_data.end(),
                         reinterpret_cast<char*>(&num_voxels),
                         reinterpret_cast<char*>(&num_voxels) + 4);
        xyzi_data.insert(xyzi_data.end(),
                         reinterpret_cast<const char*>(voxels.data()),
                         reinterpret_cast<const char*>(voxels.data()) + voxels.size() * sizeof(voxel_t));
        write_chunk("XYZI", xyzi_data);
    }

    // --- RGBA chunk ---
    {
        // Ensure full 256-color palette
        if (palette.size() != 256) {
            palette.resize(256, 0);
        }

        // Index 0 should be transparent black
        //palette[0] = 0x00000000;

        std::vector<char> rgba_data(reinterpret_cast<char*>(palette.data()),
                                    reinterpret_cast<char*>(palette.data()) + palette.size() * 4);
        write_chunk("RGBA", rgba_data);
    }

    // --- Patch MAIN children size ---
    std::streampos end_pos = out.tellp();
    uint32_t children_size = static_cast<uint32_t>(end_pos - children_start);
    
    constexpr std::streamoff offset = 4;
    out.seekp(main_chunk_pos + offset); // seek to children size

    write_u32(children_size);

    out.close();
}


octree::octree()
: m_state(STATE_EMPTY),
  m_node_count(0),
  m_voxel_count(0), 
  m_leaf_count(0),
  m_levels(0),
  m_root_side(0)
{
}

octree::octree(const octree& other)
: m_data(other.m_data),
  m_state(other.m_state),
  m_stats(other.m_stats),
  m_bbox(other.m_bbox),
  m_root_side(other.m_root_side),
  m_levels(other.m_levels),
  m_voxel_count(other.m_voxel_count),
  m_node_count(other.m_node_count),
  m_leaf_count(other.m_leaf_count)
{
}

octree::octree(const node_data &data, 
  aabb_t bbox, double root_side, 
  uint32_t levels, statistics_t stats)
{
  m_data         = data;
  m_state       = STATE_DAG;
  m_bbox        = bbox;
  m_root_side   = root_side;
  m_levels      = levels;
	m_stats       = stats;
  m_node_count  = stats.dag_node_count;
  m_leaf_count  = stats.last_level_dag_nodes;
  m_voxel_count = stats.total_voxels;
}

octree_builder::octree_builder(const scene_t& scene) 
: m_scene(scene)
{
}

uint32_t octree_builder::remove_empty_nodes()
{
  uint32_t total_removed = 0;

  // Iterate levels from leaves to just above root
  for (int level = m_octree.m_levels - 1; level > 0; --level)
  {
    const size_t num_nodes = m_octree.m_data[level].size();

    // Track empty nodes at this level
    std::vector<bool> is_empty(num_nodes, false);
    for (size_t node_id = 0; node_id < num_nodes; ++node_id)
    {
      if (!m_octree.m_data[level][node_id].has_children())
        is_empty[node_id] = true;
    }

    // Remove references to empty child nodes in parent level
    for (auto& parent_node : m_octree.m_data[level - 1])
    {
      for (int child_idx = 0; child_idx < 8; ++child_idx)
      {
        const Word child_id = parent_node.children[child_idx];
        if (child_id != k_null_node && is_empty[child_id])
        {
          parent_node.unset_child_bit(child_idx);
          parent_node.children[child_idx] = k_null_node;
          ++total_removed;
        }
      }
    }
  }

  return total_removed;
}

// Build SVO (scalar, no SIMD)
void octree_builder::build_svo(uint8_t levels, 
                               bool internal_call, 
                               opt_ref<fvec3> leaves_centers, 
                               bool attributes)
{
    using clock = std::chrono::high_resolution_clock;
    if (!internal_call)
        m_start_time = clock::now();

    // -------------------------
    // Initialize octree
    // -------------------------
    m_octree.m_bbox   = m_scene.m_aabb;
    m_octree.m_levels = levels;
    m_octree.m_root_side = std::max({
        m_octree.m_bbox.max[0] - m_octree.m_bbox.min[0],
        m_octree.m_bbox.max[1] - m_octree.m_bbox.min[1],
        m_octree.m_bbox.max[2] - m_octree.m_bbox.min[2]
    });

    // Clear previous data and create root node
    m_octree.m_data.clear();
    m_octree.m_data.resize(levels);
    m_octree.m_data[0].emplace_back(); // root node
    m_octree.m_node_count = 1;

    // Root center
    const float center[3] = {
        0.5f * (m_octree.m_bbox.min[0] + m_octree.m_bbox.max[0]),
        0.5f * (m_octree.m_bbox.min[1] + m_octree.m_bbox.max[1]),
        0.5f * (m_octree.m_bbox.min[2] + m_octree.m_bbox.max[2])
    };

    // Octant offsets
    const std::array<std::array<float,3>,8> octant_signs {{
        {-1,-1,-1}, {-1,-1,1}, {-1,1,-1}, {-1,1,1},
        { 1,-1,-1}, { 1,-1,1}, { 1,1,-1}, { 1,1,1}
    }};

    struct stack_item_t { uint32_t index; uint8_t level; float cx, cy, cz; };
    std::vector<stack_item_t> stack;

    m_octree.m_voxel_count = 0;
    const uint32_t tri_count = static_cast<uint32_t>(m_scene.m_triangles.size() / 3);

    // -------------------------
    // Process each triangle
    // -------------------------
    for (uint32_t tri_idx = 0; tri_idx < tri_count; ++tri_idx)
    {
        // Copy triangle vertices
        float triverts[3][3];
        for (int v = 0; v < 3; ++v)
            for (int d = 0; d < 3; ++d)
                triverts[v][d] = m_scene.m_triangles[tri_idx * 3 + v][d];

        // Material index for coloring
        uint32_t tri_mat_id = 0;
        if (tri_idx < m_scene.m_indexed_tri.size())
            tri_mat_id = m_scene.m_indexed_tri[tri_idx].mat_idx;

        // Start traversal from root
        stack.push_back({0, 0, center[0], center[1], center[2]});

        while (!stack.empty())
        {
            auto current = stack.back();
            stack.pop_back();

            float half = m_octree.m_root_side / float(1u << (current.level + 2));
            float halfsize[3] = {half, half, half};

            // Iterate children
            for (int oct = 0; oct < 8; ++oct)
            {
                float ccx = current.cx + octant_signs[oct][0] * half;
                float ccy = current.cy + octant_signs[oct][1] * half;
                float ccz = current.cz + octant_signs[oct][2] * half;
                float boxcenter[3] = {ccx, ccy, ccz};

                // Skip if no intersection
                if (!tri_box_overlap(boxcenter, halfsize, triverts))
                    continue;

                auto &node = m_octree.m_data[current.level][current.index];
                node.children_bitmask |= (1u << oct);

                // Allocate child if needed
                if (!node.has_child_ptr(oct) && current.level < m_octree.m_levels - 1)
                {
                    node.children[oct] = static_cast<int>(m_octree.m_data[current.level + 1].size());
                    m_octree.m_data[current.level + 1].emplace_back();
                    ++m_octree.m_node_count;

                    // Record leaf center if requested
                    if (leaves_centers && current.level == m_octree.m_levels - 2)
                        leaves_centers->get().emplace_back(std::array<float,3>{ccx, ccy, ccz});
                }

                // Push child to stack
                if (current.level + 1 < m_octree.m_levels)
                {
                    stack.push_back({static_cast<uint32_t>(node.children[oct]),
                                     static_cast<uint8_t>(current.level + 1),
                                     ccx, ccy, ccz});
                }
                // Assign attributes for leaves
                else if (attributes && !node.has_child_ptr(oct))
                {
                    const auto& material = m_scene.m_materials[tri_mat_id];
                    float color[3] = { material.diffuse_color[0],
                                       material.diffuse_color[1],
                                       material.diffuse_color[2] };

                    // Optional: texture lookup can be added here

                    node.rgb[0] = int(color[0] * 255.0f);
                    node.rgb[1] = int(color[1] * 255.0f);
                    node.rgb[2] = int(color[2] * 255.0f);
                }
            }
        }
    }

    // Remove empty nodes
    remove_empty_nodes();

    // Count voxels in final level
    for (const auto &leaf : m_octree.m_data[m_octree.m_levels - 1])
        m_octree.m_voxel_count += leaf.children_count();

    // -------------------------
    // Finalize octree metadata
    // -------------------------
    m_octree.m_state = STATE_SVO;
    m_octree.m_stats.svo_node_count = m_octree.m_node_count;
    m_octree.m_stats.last_level_svo_nodes = m_octree.m_data[m_octree.m_levels - 1].size();
    m_octree.m_stats.simulated_encoded_svo_size =
        (m_octree.m_stats.svo_node_count - m_octree.m_stats.last_level_svo_nodes) * 4;
    m_octree.m_stats.total_voxels = m_octree.m_voxel_count;

    if (!internal_call)
    {
      m_octree.m_stats.build_svo_duration = 
        std::chrono::duration<double>(clock::now() - m_start_time);

      spdlog::info("SVO build completed in {:.3f}s",
        std::chrono::duration<double>(m_octree.m_stats.build_svo_duration / 1000.0).count());
    }
}


// Build SVO AVX-512
void octree_builder::build_svo_AVX(uint8_t levels, 
                 bool internal_call, 
                 opt_ref<fvec3> leaves_centers, 
                 bool attributes)
{
  using clock = std::chrono::high_resolution_clock;
  m_start_time = clock::now();

  m_octree.m_bbox   = m_scene.m_aabb;
  m_octree.m_levels = levels;

  float side_x = m_octree.m_bbox.max[0] - m_octree.m_bbox.min[0];
  float side_y = m_octree.m_bbox.max[1] - m_octree.m_bbox.min[1];
  float side_z = m_octree.m_bbox.max[2] - m_octree.m_bbox.min[2];
  m_octree.m_root_side = std::max({side_x, side_y, side_z});

  m_octree.m_data.clear();
  m_octree.m_data.resize(m_octree.m_levels);
  m_octree.m_data[0].emplace_back(); // root

  __m128 bbox_min = _mm_setr_ps(m_octree.m_bbox.min[0], m_octree.m_bbox.min[1], m_octree.m_bbox.min[2], 0.0f);
  __m128 bbox_max = _mm_setr_ps(m_octree.m_bbox.max[0], m_octree.m_bbox.max[1], m_octree.m_bbox.max[2], 0.0f);
  __m128 center   = _mm_mul_ps(_mm_add_ps(bbox_min, bbox_max), _mm_set1_ps(0.5f));

  float center_x = _mm_cvtss_f32(center);
  float center_y = _mm_cvtss_f32(_mm_shuffle_ps(center, center, _MM_SHUFFLE(1, 1, 1, 1)));
  float center_z = _mm_cvtss_f32(_mm_shuffle_ps(center, center, _MM_SHUFFLE(2, 2, 2, 2)));

  const __m128 sign_table[8] = {
    _mm_setr_ps(-1, -1, -1, 0), _mm_setr_ps(-1, -1, +1, 0),
    _mm_setr_ps(-1, +1, -1, 0), _mm_setr_ps(-1, +1, +1, 0),
    _mm_setr_ps(+1, -1, -1, 0), _mm_setr_ps(+1, -1, +1, 0),
    _mm_setr_ps(+1, +1, -1, 0), _mm_setr_ps(+1, +1, +1, 0)
  };

  const uint32_t tri_count = static_cast<uint32_t>(m_scene.m_triangles.size() / 3);

  struct stack_item_t { uint32_t index; uint8_t level; float cx, cy, cz; };
  std::vector<stack_item_t> stack;

  for (uint32_t tri_base = 0; tri_base < tri_count; tri_base += 8) 
  {
    tri8_soa_t tri_batch;
    alignas(32) float v0x[8], v0y[8], v0z[8];
    alignas(32) float v1x[8], v1y[8], v1z[8];
    alignas(32) float v2x[8], v2y[8], v2z[8];

    for (int i = 0; i < 8; ++i) 
    {
      uint32_t idx = std::min(tri_base + i, tri_count - 1);
      const auto* tri = (idx * 3 < m_scene.m_triangles.size()) ? &m_scene.m_triangles[idx * 3] : nullptr;
      v0x[i] = tri[0][0]; v0y[i] = tri[0][1]; v0z[i] = tri[0][2];
      v1x[i] = tri[1][0]; v1y[i] = tri[1][1]; v1z[i] = tri[1][2];
      v2x[i] = tri[2][0]; v2y[i] = tri[2][1]; v2z[i] = tri[2][2];
    }

    tri_batch.v0x = _mm256_load_ps(v0x); tri_batch.v0y = _mm256_load_ps(v0y); tri_batch.v0z = _mm256_load_ps(v0z);
    tri_batch.v1x = _mm256_load_ps(v1x); tri_batch.v1y = _mm256_load_ps(v1y); tri_batch.v1z = _mm256_load_ps(v1z);
    tri_batch.v2x = _mm256_load_ps(v2x); tri_batch.v2y = _mm256_load_ps(v2y); tri_batch.v2z = _mm256_load_ps(v2z);

    stack.push_back({0, 0, center_x, center_y, center_z});

    while (!stack.empty()) 
    {
      stack_item_t current = stack.back(); stack.pop_back();

      float half = m_octree.m_root_side / float(1u << (current.level + 2));
      __m256 half_vec = _mm256_set1_ps(half);

      for (int i = 0; i < 8; ++i) 
      {
        alignas(16) float signs[4];
        _mm_store_ps(signs, sign_table[i]);

        float ccx = current.cx + signs[0] * half;
        float ccy = current.cy + signs[1] * half;
        float ccz = current.cz + signs[2] * half;
        
        int bits = test_tri_box_avx_batch8({ccx, ccy, ccz}, half, tri_batch);
        if (bits) 
        {
          auto& node = m_octree.m_data[current.level][current.index];
          node.children_bitmask |= (1u << i);

          if (!node.has_child_ptr(i)) 
          {
            if (current.level < m_octree.m_levels - 1) 
            {
              node.children[i] = static_cast<int>(m_octree.m_data[current.level + 1].size());
              m_octree.m_data[current.level + 1].emplace_back();
              ++m_octree.m_node_count;

              if (leaves_centers && current.level == m_octree.m_levels - 2)
                leaves_centers->get().emplace_back(std::array<float, 3>{ccx, ccy, ccz});
            }
          }

          if (current.level + 1 < m_octree.m_levels) 
          {
            stack.push_back({static_cast<uint32_t>(node.children[i]),
                             static_cast<uint8_t>(current.level + 1),
                             ccx, ccy, ccz});
          }
        }
      }
    }
  }

  auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        clock::now() - m_start_time).count();

  if (!internal_call)
    std::printf("Finished: Node Count = %u | Time: %lld ms\n", m_octree.m_node_count, static_cast<long long>(elapsed_ms));

  remove_empty_nodes();

  if (!internal_call) {
    auto end_time = clock::now();
    m_octree.m_stats.build_svo_duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - m_start_time);
  }

  // Count voxels in final level
  for (Word i = 0; i < m_octree.m_data[m_octree.m_levels - 1].size(); ++i) 
    m_octree.m_voxel_count += m_octree.m_data[m_octree.m_levels - 1][i].children_count();

  m_octree.m_state = STATE_SVO;
    
  m_octree.m_stats.svo_node_count = m_octree.m_node_count;
  m_octree.m_stats.last_level_svo_nodes = m_octree.m_data[m_octree.m_levels - 1].size();
  m_octree.m_stats.simulated_encoded_svo_size = (m_octree.m_stats.svo_node_count - m_octree.m_stats.last_level_svo_nodes) * 4;
  m_octree.m_stats.total_voxels = m_octree.m_voxel_count;
  
  if (!internal_call) {
    auto build_svo_time = m_octree.m_stats.build_svo_duration;
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(build_svo_time);
    auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(build_svo_time - seconds);
    spdlog::info("OK! [{}s {}ms]", static_cast<long long>(seconds.count()), static_cast<long long>(milliseconds.count()));
  }
}






size_t octree_builder::get_memory_footprint() 
{
  size_t mem = sizeof(octree);
  for (int i = 0; i < m_octree.m_data.size(); ++i) 
  {
    mem += m_octree.m_data[i].capacity() * sizeof(octree_node_t);
    mem += sizeof(std::vector<octree_node_t>);
  }
  return mem;
}




// Initializes the level for each child pointer to be in the next level
void octree_builder::initialize_children_levels() 
{
  // Correcting child levels, in case multiple build steps were used
  for (uint32_t level = 0; level < m_octree.m_levels; ++level) 
    for (Word node_index = 0; node_index < m_octree.m_data[level].size(); ++node_index) 
      for (uint32_t c = 0; c < 8; ++c) 
        m_octree.m_data[level][node_index].children_levels[c] = level + 1;
}

// TODO: Build original
/*
void octree_builder::build_svo(uint8_t levels, 
                 bool internal_call, 
                 opt_ref<fvec3> leaves_centers, 
                 bool attributes)
{

}
*/
#include <stack>
#include <cstring>


void octree_builder::propagate_yuv()
{
    for (int lev = m_octree.m_levels - 2; lev >= 0; lev--)
    {
        for (auto& parent : m_octree.m_data[lev])
        {
            // Find the first valid child with a color
            bool color_set = false;
            for (int i = 0; i < 8; ++i)
            {
                if (parent.has_child(i))
                {
                    const auto& child = m_octree.m_data[lev + 1][parent.children[i]];
                    parent.yuv = child.yuv; // Copy child's color to parent
                    color_set = true;
                    break;
                }
            }

            // If no children, set black by default
            if (!color_set)
                parent.yuv = {0.0f, 0.0f, 0.0f};
        }
    }
}
#ifdef AA 

void octree_builder::propagate_yuv()
{
 for (int lev = m_octree.m_levels - 2; lev >= 0; lev--)
    {
      for (auto& parent : m_octree.m_data[lev])
      {
        std::array<float, 3> sum = {0.0f, 0.0f, 0.0f};
        int count = 0;

        // Aggregate YUV from children
        for (int i = 0; i < 8; ++i)
        {
          if (parent.has_child(i))
          {
            const auto& child = m_octree.m_data[lev + 1][parent.children[i]];
            for (int chan = 0; chan < 3; ++chan)
              sum[chan] += child.yuv[chan];
            ++count;
          }
        }

        if (count > 0)
        {
          for (int chan = 0; chan < 3; ++chan)
            parent.yuv[chan] = sum[chan] / count;

          // Store residual (difference from parent average) in children
          for (int i = 0; i < 8; ++i)
          {
            if (parent.has_child(i))
            {
              auto& child = m_octree.m_data[lev + 1][parent.children[i]];
              for (int chan = 0; chan < 3; ++chan)
                child.yuv[chan] -= parent.yuv[chan];
            }
          }
        }
        else
        {
          parent.yuv = {0.0f, 0.0f, 0.0f};
        }
      }
    }
  }

#endif 
  float color_distance_rgb(const uint8_t* c1, const uint8_t* c2) {
    int dr = int(c1[0]) - int(c2[0]);
    int dg = int(c1[1]) - int(c2[1]);
    int db = int(c1[2]) - int(c2[2]);
    return std::sqrt(dr * dr + dg * dg + db * db);
}


void octree_builder::build_svo_with_attrs(uint32_t levels,
                                          bool internal_call,
                                          opt_ref<fvec3> leaves_centers,
                                          bool attributes)
{
  std::vector<std::array<float, 3>> tree_colors;
    struct voxel_yuv_t 
  {
    std::array<float, 3> position;
    std::array<float, 3> yuv;
  };
  std::vector<voxel_yuv_t> world_voxels;


  m_octree.m_attributes = true;
  m_octree.m_bbox = m_scene.m_aabb;
  m_octree.m_levels = levels;

  // Compute root bounding cube side length
  const float side_x = m_octree.m_bbox.max[0] - m_octree.m_bbox.min[0];
  const float side_y = m_octree.m_bbox.max[1] - m_octree.m_bbox.min[1];
  const float side_z = m_octree.m_bbox.max[2] - m_octree.m_bbox.min[2];
  m_octree.m_root_side = std::max(std::max(side_x, side_y), side_z);

  // Allocate root level
  m_octree.m_data.clear();
  m_octree.m_data.resize(levels);
  m_octree.m_data[0].push_back(octree_node_t{});

  struct stack_item_t {
    uint32_t index;
    uint8_t level;
    float center[3];
  };

  std::stack<stack_item_t> stack;

  float bbox_center[3] = {
    0.5f * (m_octree.m_bbox.min[0] + m_octree.m_bbox.max[0]),
    0.5f * (m_octree.m_bbox.min[1] + m_octree.m_bbox.max[1]),
    0.5f * (m_octree.m_bbox.min[2] + m_octree.m_bbox.max[2])
  };

  float children_centers[8][3];

  const uint32_t tri_count = static_cast<uint32_t>(m_scene.m_triangles.size() / 3);

  for (uint32_t i_tri = 0; i_tri < tri_count; ++i_tri)
  {
    const uint32_t tri_mat_id = (i_tri < m_scene.m_indexed_tri.size())
                              ? m_scene.m_indexed_tri[i_tri].mat_idx : 0;

    stack.push({0, 0, {bbox_center[0], bbox_center[1], bbox_center[2]}});

    while (!stack.empty())
    {
      stack_item_t qi = stack.top(); stack.pop();

      float k = float(m_octree.m_root_side) / float(1U << (qi.level + 2));

      for (int c = 0; c < 8; ++c)
      {
        children_centers[c][0] = qi.center[0] + ((c & 1) ? +k : -k);
        children_centers[c][1] = qi.center[1] + ((c & 2) ? +k : -k);
        children_centers[c][2] = qi.center[2] + ((c & 4) ? +k : -k);
      }

      octree_node_t& node = m_octree.m_data[qi.level][qi.index];

      float triverts[3][3];
      for (int v = 0; v < 3; ++v)
      {
        const auto& vert = m_scene.m_triangles[i_tri * 3 + v];
        triverts[v][0] = vert[0];
        triverts[v][1] = vert[1];
        triverts[v][2] = vert[2];
      }

      for (int i = 7; i >= 0; --i)
      {
        float boxhalfsize[3] = {k, k, k};
        float boxcenter[3] = {
          children_centers[i][0],
          children_centers[i][1],
          children_centers[i][2]
        };

        if (!tri_box_overlap(boxcenter, boxhalfsize, triverts))
          continue;

        node.children_bitmask |= (1u << i);

        if (!node.has_child_ptr(i) && (qi.level < (m_octree.m_levels - 1)))
        {
          node.children[i] = static_cast<int>(m_octree.m_data[qi.level + 1].size());
          m_octree.m_data[qi.level + 1].push_back(octree_node_t{});
          m_octree.m_node_count++;
        }

        if ((qi.level + 1) < m_octree.m_levels)
        {
          stack_item_t new_item;
          new_item.index = node.children[i];
          new_item.level = qi.level + 1;
          new_item.center[0] = boxcenter[0];
          new_item.center[1] = boxcenter[1];
          new_item.center[2] = boxcenter[2];
          stack.push(new_item);
        }
        else if (!node.has_child_ptr(i))
        {
          const auto& material = m_scene.m_materials[tri_mat_id];
          const auto& tri = m_scene.m_indexed_tri[i_tri];
          const std::string& texture_name = material.texture;
          float color[3] = {0.f, 0.f, 0.f};

          bool textured = tri.tc_idx[0] != -1 && tri.tc_idx[1] != -1 && tri.tc_idx[2] != -1;

          if (textured && !texture_name.empty())
          {
            float u, v, w;
            barycentric(qi.center, triverts, u, v, w);

            float t0[2] = {
              m_scene.m_tex_coords[tri.tc_idx[0]][0],
              m_scene.m_tex_coords[tri.tc_idx[0]][1]
            };
            float t1[2] = {
              m_scene.m_tex_coords[tri.tc_idx[1]][0],
              m_scene.m_tex_coords[tri.tc_idx[1]][1]
            };
            float t2[2] = {
              m_scene.m_tex_coords[tri.tc_idx[2]][0],
              m_scene.m_tex_coords[tri.tc_idx[2]][1]
            };

            float tc[2] = {
              u * t0[0] + v * t1[0] + w * t2[0],
              u * t0[1] + v * t1[1] + w * t2[1]
            };

            tc[0] = std::fmod(std::fmod(tc[0], 1.0f) + 1.0f, 1.0f);
            tc[1] = std::fmod(std::fmod(tc[1], 1.0f) + 1.0f, 1.0f);

            auto it = m_scene.m_textures.find(texture_name);
            if (it != m_scene.m_textures.end())
            {
              const auto& texture = it->second;
              int x = std::clamp(int(tc[0] * texture.width), 0, texture.width - 1);
              int y = std::clamp(int(tc[1] * texture.height), 0, texture.height - 1);
              size_t index = (y * texture.width + x) * texture.channels;

              if (index + 2 < texture.data.size())
              {
                color[0] = texture.data[index + 0] / 255.0f;
                color[1] = texture.data[index + 1] / 255.0f;
                color[2] = texture.data[index + 2] / 255.0f;
              }
            }
          }
          else
          {
            color[0] = material.diffuse_color[0];
            color[1] = material.diffuse_color[1];
            color[2] = material.diffuse_color[2];
          }

   
          // Convert RGB (0.0 - 1.0) to 8-bit (0 - 255)
          int r = int(color[0] * 255.0);
          int g = int(color[1] * 255.0);
          int b = int(color[2] * 255.0);

          node.yuv[0] = r;//uint8_t( 0.299f   * r + 0.587f   * g + 0.114f   * b);
          node.yuv[1] = g;//uint8_t(-0.14713f * r - 0.28886f * g + 0.436f   * b + 128);
          node.yuv[2] = b;//uint8_t( 0.615f   * r - 0.51499f * g - 0.10001f * b + 128);

          //node.yuv[0] = uint8_t( 0.299f   * r + 0.587f   * g + 0.114f   * b);
          //node.yuv[1] = uint8_t(-0.14713f * r - 0.28886f * g + 0.436f   * b + 128);
          //node.yuv[2] = uint8_t( 0.615f   * r - 0.51499f * g - 0.10001f * b + 128);

          m_octree.m_voxel_count++;
          m_octree.m_leaf_count++;
          
          /*
          // STore Voxel with RGB
          voxel_yuv_t voxel;
          voxel.yuv[0] = node.yuv[0];
          voxel.yuv[1] = node.yuv[1];
          voxel.yuv[2] = node.yuv[2];
          voxel.position[0] = children_centers[i][0];
          voxel.position[1] = children_centers[i][1];
          voxel.position[2] = children_centers[i][2];
          world_voxels.push_back(voxel);
          */
        }
      }
    }
  }




  
#ifdef WORKS
  { 
    const float COLOR_THRESHOLD = 20.0f; 
    float bbox_min[3], bbox_max[3];
    bbox_min[0] =  DBL_MAX;
    bbox_min[1] =  DBL_MAX;
    bbox_min[2] =  DBL_MAX;

    bbox_max[0] = -DBL_MAX;
    bbox_max[1] = -DBL_MAX;
    bbox_max[2] = -DBL_MAX;

    // Compute bounding box
for (const auto& p : world_voxels) 
{
    bbox_min[0] = std::min(bbox_min[0], p.position[0]);
    bbox_min[1] = std::min(bbox_min[1], p.position[1]);
    bbox_min[2] = std::min(bbox_min[2], p.position[2]);

    bbox_max[0] = std::max(bbox_max[0], p.position[0]);
    bbox_max[1] = std::max(bbox_max[1], p.position[1]);
    bbox_max[2] = std::max(bbox_max[2], p.position[2]);
}

float extent[3] = {
    bbox_max[0] - bbox_min[0],
    bbox_max[1] - bbox_min[1],
    bbox_max[2] - bbox_min[2]
};

int output_resolution = std::min(1 << m_octree.m_levels, 256);
double scale = static_cast<double>(output_resolution - 1) / std::max({extent[0], extent[1], extent[2]});

float offset[3] = { bbox_min[0], bbox_min[1], bbox_min[2] };

int dimensions[3] = {0, 0, 0};
std::vector<voxel_t> voxels;

// Palette index 0 reserved for transparency, so start palette with empty
std::vector<std::array<uint8_t, 3>> clustered_palette;
std::vector<uint32_t> palette;  // final RGBA palette values

std::map<uint32_t, int> cluster_map; // quick lookup by exact quantized color

for (const auto& v : world_voxels)
{
    float norm[3] = {
        (v.position[0] - offset[0]) * scale,
        (v.position[1] - offset[1]) * scale,
        (v.position[2] - offset[2]) * scale
    };

    int grid[3];
    for (int i = 0; i < 3; ++i) 
    {
        int rounded = static_cast<int>(norm[i] + (norm[i] < 0.0f ? -0.5f : 0.5f));
        grid[i] = std::clamp(rounded, 0, 255);
    }

    // Convert YUV to RGB
    int yf = static_cast<int>(v.yuv[0]);
    int uf = static_cast<int>(v.yuv[1]);
    int vf = static_cast<int>(v.yuv[2]);
    uint8_t rgb[3];
    rgb[0] = CYCbCr2R(yf, uf, vf);
    rgb[1] = CYCbCr2G(yf, uf, vf);
    rgb[2] = CYCbCr2B(yf, uf, vf);

    // Pack RGB to quantized key for quick map lookup
    uint32_t color_key = (static_cast<uint32_t>(rgb[0]) << 16) |
                         (static_cast<uint32_t>(rgb[1]) << 8)  |
                         (static_cast<uint32_t>(rgb[2]));

    int palette_index = 2;

    auto it = cluster_map.find(color_key);
    if (it != cluster_map.end()) {
        // Exact quantized color found, reuse index
        palette_index = it->second;
    } else {
        // No exact match, search clustered_palette for close colors
        int best_match = -1;
        float best_dist_sq = COLOR_THRESHOLD * COLOR_THRESHOLD;

        for (size_t i = 0; i < clustered_palette.size(); ++i) {
            float dr = float(rgb[0]) - clustered_palette[i][0];
            float dg = float(rgb[1]) - clustered_palette[i][1];
            float db = float(rgb[2]) - clustered_palette[i][2];
            float dist_sq = dr*dr + dg*dg + db*db;

            if (dist_sq < best_dist_sq) {
                best_dist_sq = dist_sq;
                best_match = static_cast<int>(i + 1); // +1 for palette index offset (0 reserved)
            }
        }

        if (best_match != -1) {
            palette_index = best_match;
            // Cache exact color key to that palette index for speed
            cluster_map[color_key] = palette_index;
        } else {
            // No close match, add new color if room
            if (clustered_palette.size() < 255) {
                clustered_palette.push_back({ rgb[0], rgb[1], rgb[2] });
                uint32_t rgba = (255u << 24) | (rgb[2] << 16) | (rgb[1] << 8) | rgb[0];
                palette.push_back(rgba);

                palette_index = static_cast<int>(palette.size()) - 1; // new index (1-based)
                cluster_map[color_key] = palette_index;
            } else {
                // Palette full, fallback to closest found or index 1
                palette_index = (best_match != -1) ? best_match : 2;
            }
        }
    }

    voxels.push_back({
        static_cast<uint8_t>(grid[0]),
        static_cast<uint8_t>(grid[1]),
        static_cast<uint8_t>(grid[2]),
        static_cast<uint8_t>(palette_index)
    });

    for (int i = 0; i < 3; ++i)
        dimensions[i] = std::max(dimensions[i], grid[i] + 1);
}

// Build vox_palette 256 colors with transparent index 0
std::vector<uint32_t> vox_palette(256, 0);
for (size_t i = 0; i < palette.size(); ++i) {
    vox_palette[i] = palette[i];
}

write_vox_file("new_output.vox",
               voxels,
               dimensions[0], dimensions[1], dimensions[2],
               vox_palette);

   
  }
  #endif 
  // this works
  // export_color_palette("test.png");
  //propagate_yuv();
   //export_color_palette("test.png");

}

/*
  // What If i just convert to vox here.
  std::vector<uint8_t> palette;
  palette.reserve(tree_colors.size() * 3);  // reserve based on actual input

  for (const auto& yuv : tree_colors)
  {
    int yf = static_cast<int>(yuv[0]);
    int uf = static_cast<int>(yuv[1]);
    int vf = static_cast<int>(yuv[2]);

    int r = yf ;//CYCbCr2R(yf, uf, vf);
    int g = uf ;//CYCbCr2G(yf, uf, vf);
    int b = vf ;//CYCbCr2B(yf, uf, vf);

    palette.push_back(static_cast<uint8_t>(r));
    palette.push_back(static_cast<uint8_t>(g));
    palette.push_back(static_cast<uint8_t>(b));
  }

  size_t color_count = palette.size() / 3;

  // Round up to the nearest square size
  int w = static_cast<int>(std::ceil(std::sqrt(color_count)));
  int h = static_cast<int>(std::ceil(static_cast<float>(color_count) / w));
  std::vector<uint8_t> image(w * h * 3, 0);  // default black padding

  for (size_t i = 0; i < color_count; ++i)
  {
    image[i * 3 + 0] = palette[i * 3 + 0];
    image[i * 3 + 1] = palette[i * 3 + 1];
    image[i * 3 + 2] = palette[i * 3 + 2];
  }

  stbi_write_png("RAW.png", w, h, 3, image.data(), w * 3);

*/



#ifdef AAA 
void octree_builder::build_svo(uint8_t levels, 
                 bool internal_call, 
                 opt_ref<fvec3> leaves_centers, 
                 bool attributes)

//void octree_builder::build_svo(uint8_t levels, bool internal_call,
//  std::vector<std::array<float, 3>>* leaves_centers, 
//  bool attributes)
{
  auto start_time = std::chrono::high_resolution_clock::now();

  m_octree.m_bbox   = m_scene.m_aabb;
  m_octree.m_levels = levels;

  float side_x = m_octree.m_bbox.max[0] - m_octree.m_bbox.min[0];
  float side_y = m_octree.m_bbox.max[1] - m_octree.m_bbox.min[1];
  float side_z = m_octree.m_bbox.max[2] - m_octree.m_bbox.min[2];
  m_octree.m_root_side = std::max({side_x, side_y, side_z});
  //std::cout << m_octree.m_root_side << std::endl;

  m_octree.m_data.clear();
  m_octree.m_data.resize(m_octree.m_levels);
  m_octree.m_data[0].emplace_back(); // root

  __m128 bbox_min = _mm_setr_ps(m_octree.m_bbox.min[0], m_octree.m_bbox.min[1], m_octree.m_bbox.min[2], 0.0f);
  __m128 bbox_max = _mm_setr_ps(m_octree.m_bbox.max[0], m_octree.m_bbox.max[1], m_octree.m_bbox.max[2], 0.0f);
  __m128 center   = _mm_mul_ps(_mm_add_ps(bbox_min, bbox_max), _mm_set1_ps(0.5f));

  float center_x = _mm_cvtss_f32(center);
  float center_y = _mm_cvtss_f32(_mm_shuffle_ps(center, center, _MM_SHUFFLE(1, 1, 1, 1)));
  float center_z = _mm_cvtss_f32(_mm_shuffle_ps(center, center, _MM_SHUFFLE(2, 2, 2, 2)));

  //float root_side = 2.0f;
  //float center_x = 0.0f;
  //float center_y = 0.0f;
  //float center_z = 0.0f;


  const __m128 sign_table[8] = {
    _mm_setr_ps(-1, -1, -1, 0), _mm_setr_ps(-1, -1, +1, 0),
    _mm_setr_ps(-1, +1, -1, 0), _mm_setr_ps(-1, +1, +1, 0),
    _mm_setr_ps(+1, -1, -1, 0), _mm_setr_ps(+1, -1, +1, 0),
    _mm_setr_ps(+1, +1, -1, 0), _mm_setr_ps(+1, +1, +1, 0)
  };

  const uint32_t tri_count = static_cast<uint32_t>(m_scene.m_triangles.size() / 3);

  struct stack_item_t { uint32_t index; uint8_t level; float cx, cy, cz; };
  std::vector<stack_item_t> stack;

  for (uint32_t tri_base = 0; tri_base < tri_count; tri_base += 8) 
  {
    tri8_soa_t tri_batch;
    alignas(32) float v0x[8], v0y[8], v0z[8];
    alignas(32) float v1x[8], v1y[8], v1z[8];
    alignas(32) float v2x[8], v2y[8], v2z[8];

    for (int i = 0; i < 8; ++i) 
    {
      uint32_t idx = std::min(tri_base + i, tri_count - 1);
      const auto* tri = (idx * 3 < m_scene.m_triangles.size()) ? &m_scene.m_triangles[idx * 3] : nullptr;
      v0x[i] = tri[0][0]; v0y[i] = tri[0][1]; v0z[i] = tri[0][2];
      v1x[i] = tri[1][0]; v1y[i] = tri[1][1]; v1z[i] = tri[1][2];
      v2x[i] = tri[2][0]; v2y[i] = tri[2][1]; v2z[i] = tri[2][2];
    }

    tri_batch.v0x = _mm256_load_ps(v0x); tri_batch.v0y = _mm256_load_ps(v0y); tri_batch.v0z = _mm256_load_ps(v0z);
    tri_batch.v1x = _mm256_load_ps(v1x); tri_batch.v1y = _mm256_load_ps(v1y); tri_batch.v1z = _mm256_load_ps(v1z);
    tri_batch.v2x = _mm256_load_ps(v2x); tri_batch.v2y = _mm256_load_ps(v2y); tri_batch.v2z = _mm256_load_ps(v2z);

    stack.push_back({0, 0, center_x, center_y, center_z});

    while (!stack.empty()) 
    {
      stack_item_t current = stack.back(); stack.pop_back();

      float half = m_octree.m_root_side / float(1u << (current.level + 2));
      //float half = m_octree.m_root_side / float(1u << (current.level + 2));
      __m256 half_vec = _mm256_set1_ps(half);

      for (int i = 0; i < 8; ++i) 
      {
        alignas(16) float signs[4];
        _mm_store_ps(signs, sign_table[i]);

        float ccx = current.cx + signs[0] * half;
        float ccy = current.cy + signs[1] * half;
        float ccz = current.cz + signs[2] * half;
        
        int bits = test_tri_box_avx_batch8({ccx, ccy, ccz}, half, tri_batch);
        if (bits) 
        {
          auto& node = m_octree.m_data[current.level][current.index];
          node.children_bitmask |= (1u << i);

          if (!node.has_child_ptr(i)) 
          {
            if (current.level < m_octree.m_levels - 1) 
            {
              node.children[i] = static_cast<int>(m_octree.m_data[current.level + 1].size());
              m_octree.m_data[current.level + 1].emplace_back();
              ++m_octree.m_node_count;

              if (leaves_centers && current.level == m_octree.m_levels - 2)
                leaves_centers->get().emplace_back(std::array<float, 3>{ccx, ccy, ccz});
                //leaves_centers->emplace_back(std::array<float, 3>{ccx, ccy, ccz});
            }
          }

          if (current.level + 1 < m_octree.m_levels) 
          {
            stack.push_back({static_cast<uint32_t>(node.children[i]),
                             static_cast<uint8_t>(current.level + 1),
                             ccx, ccy, ccz});
          }
        }
      }
    }
  }

  auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::high_resolution_clock::now() - start_time).count();

  //if (!internal_call)
  //  std::printf("Finished: Node Count = %u | Time: %lld ms\n", m_octree.m_node_count, static_cast<long long>(elapsed_ms));

  //clean_empty_nodes();

  if (!internal_call) {
    /*
      auto end_time = std::chrono::high_resolution_clock::now();
      m_stats.svo_build_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - m_start_time);
    */
    }

  // Count voxels in final level
  for (Word i = 0; i < m_octree.m_data[m_octree.m_levels - 1].size(); ++i) 
    m_octree.m_voxel_count += m_octree.m_data[m_octree.m_levels - 1][i].children_count();

  
  m_state = STATE_SVO;
    /*
  m_stats.svo_node_count = m_n_nodes;
  m_stats.svo_node_last_level_count = m_data[m_levels - 1].size();
  m_stats.simulated_encoded_svo_size = (m_stats.svo_node_count - m_stats.svo_node_last_level_count) * 4;
  m_stats.total_voxel_count = m_n_voxels;
  */
  if (!internal_call) {
    /*
    auto build_svo_time = m_stats.svo_build_time;
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(build_svo_time);
    auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(build_svo_time - seconds);
    spdlog::info("OK! [{}s {}ms]", static_cast<long long>(seconds.count()), static_cast<long long>(milliseconds.count()));
    */
    }
}
#endif 
#include "oasis/threadpool.hpp"
#include <future>
#include <unordered_map>
#include <mutex>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <fstream>
#include <thread>
#include <future>
#include <mutex>
#include <unordered_map>
#include <chrono>

void octree_builder::build_dag(
  uint32_t levels,
  uint32_t step_level,
  bool verbose,
  bool attributes
) {
  
  std::vector<std::array<float, 3>> leaves_centers;

  uint32_t step_levels = step_level + 1u;
   build_svo(step_levels, true, leaves_centers, attributes);
  //build_svo(step_levels, true, &leaves_centers, attributes);

  float lhs = m_octree.m_root_side / float(1u << (step_levels + 1));
  std::array<float, 3> corners[8] = {
    {-lhs, -lhs, -lhs}, {-lhs, -lhs, +lhs}, {-lhs, +lhs, -lhs}, {-lhs, +lhs, +lhs},
    {+lhs, -lhs, -lhs}, {+lhs, -lhs, +lhs}, {+lhs, +lhs, -lhs}, {+lhs, +lhs, +lhs}
  };

  std::mutex map_mutex;
  std::unordered_map<uint32_t, std::unique_ptr<octree_builder>> leaves_builders;

  thread_pool pool(std::thread::hardware_concurrency());
  std::vector<std::future<void>> futures;

  const auto& last_level_nodes = m_octree.m_data[m_octree.m_levels - 1];

  for (int i = 0; i < last_level_nodes.size(); ++i) {
    for (int j = 0; j < 8; ++j) {
      if (!last_level_nodes[i].has_child(j)) continue;

      futures.push_back(pool.enqueue([&, i, j] {
        std::array<float, 3> new_center = {
          leaves_centers[i][0] + corners[j][0],
          leaves_centers[i][1] + corners[j][1],
          leaves_centers[i][2] + corners[j][2]
        };

        scene_t subscene = m_scene;
        subscene.m_aabb.min = {
          new_center[0] - lhs, new_center[1] - lhs, new_center[2] - lhs
        };
        subscene.m_aabb.max = {
          new_center[0] + lhs, new_center[1] + lhs, new_center[2] + lhs
        };

        auto builder = std::make_unique<octree_builder>(subscene);
        builder->build_svo(levels - step_levels, true, std::nullopt, attributes);
        builder->to_dag(true);

        std::lock_guard<std::mutex> lock(map_mutex);
        leaves_builders[i * 8 + j] = std::move(builder);
      }));
    }
  }

  for (auto& f : futures) f.get();

  m_octree.m_data.resize(levels);
  m_octree.m_levels = levels;

  for (int i = 0; i < m_octree.m_data[step_levels - 1].size(); ++i) {
    for (int j = 0; j < 8; ++j) {
      if (!m_octree.m_data[step_levels - 1][i].has_child(j)) continue;

      auto it = leaves_builders.find(i * 8 + j);
      if (it == leaves_builders.end()) continue;

      const octree& oct = it->second->data();
      m_octree.m_data[step_levels - 1][i].children[j] = (Word)m_octree.m_data[step_levels].size();

      for (uint32_t k = step_levels; k < levels; ++k) {
        std::vector<octree_node_t> adjusted_nodes = oct.m_data[k - step_levels];

        if (k < levels - 1) {
          Word offset = (Word)m_octree.m_data[k + 1].size();
          for (octree_node_t& node : adjusted_nodes) {
            for (int n = 0; n < 8; ++n) {
              if (node.has_child_ptr(n))
                node.children[n] += offset;
            }
          }
        }

        m_octree.m_data[k].insert(
          m_octree.m_data[k].end(),
          adjusted_nodes.begin(),
          adjusted_nodes.end()
        );
      }
    }
  }

  to_dag(true);
}







void YUVtoRGB(uint8_t y, uint8_t u, uint8_t v, uint8_t& r, uint8_t& g, uint8_t& b) {
    float yf = float(y);
    float uf = float(u) - 128.0f;
    float vf = float(v) - 128.0f;

    float rf = yf + 1.13983f * vf;
    float gf = yf - 0.39465f * uf - 0.58060f * vf;
    float bf = yf + 2.03211f * uf;

    r = static_cast<uint8_t>(std::clamp(int(rf + 0.5f), 0, 255));
    g = static_cast<uint8_t>(std::clamp(int(gf + 0.5f), 0, 255));
    b = static_cast<uint8_t>(std::clamp(int(bf + 0.5f), 0, 255));
}

std::array<float, 3> reconstruct_yuv(const octree_node_t& node, int level, const std::vector<std::vector<octree_node_t>>& data) {
    std::array<float, 3> yuv = {0.0f, 0.0f, 0.0f};
    int current_index = &node - &data[level][0];

    // Traverse from root down to current level
    for (int lev = 0; lev <= level; ++lev) {
        const auto& current_node = data[lev][current_index];
        for (int c = 0; c < 3; ++c)
            yuv[c] += current_node.yuv[c];

        // Don't proceed if this is the last level
        if (lev == level) break;

        // Find which child we are in
        bool found = false;
        for (const auto& parent : data[lev]) {
            for (int i = 0; i < 8; ++i) {
                if (parent.has_child(i) && parent.children[i] == current_index) {
                    current_index = &parent - &data[lev][0];
                    found = true;
                    break;
                }
            }
            if (found) break;
        }
    }

    return yuv;
}

void octree_builder::export_color_palette(const char* filename) {
    spdlog::info("export color palette");

    std::set<std::array<uint8_t, 3>> unique_colors;



    for (int level = 0; level < m_octree.m_levels; ++level) {
        for (const auto& node : m_octree.m_data[level]) {
            if (!node.has_children()) {
                std::array<float, 3> yuv = reconstruct_yuv(node, level, m_octree.m_data);

                // Clamp and convert to 8-bit YUV
                uint8_t y = static_cast<uint8_t>(std::clamp(int(yuv[0] + 0.5f), 0, 255));
                uint8_t u = static_cast<uint8_t>(std::clamp(int(yuv[1] + 0.5f), 0, 255));
                uint8_t v = static_cast<uint8_t>(std::clamp(int(yuv[2] + 0.5f), 0, 255));

                unique_colors.insert({y, u, v});
            }
        }
    }

    size_t palette_size = unique_colors.size();
    if (palette_size == 0) return;

    std::vector<uint8_t> image_data(palette_size * 3);
    size_t idx = 0;

    for (const auto& yuv : unique_colors) {
        uint8_t r, g, b;
        YUVtoRGB(yuv[0], yuv[1], yuv[2], r, g, b);
        image_data[idx++] = r;
        image_data[idx++] = g;
        image_data[idx++] = b;
    }

    spdlog::info("writing palette PNG to {}", filename);
    //stbi_write_png(filename, palette_size, 1, 3, image_data.data(), palette_size * 3);
}


#ifdef WORKSBEFOREPROP
void octree_builder::export_color_palette(const char* filename) {
  spdlog::info("export color pallete");
    std::set<std::array<uint8_t, 3>> unique_yuvs;

    // Collect unique YUVs from all levels (optionally only leaf level)
    for (int32_t level = 0; level < m_octree.m_levels; ++level) {
        for (const auto& node : m_octree.m_data[level]) {
            //if (!node.has_children()) 
            {
                unique_yuvs.insert({{
                    static_cast<uint8_t>(node.yuv[0]),
                    static_cast<uint8_t>(node.yuv[1]),
                    static_cast<uint8_t>(node.yuv[2])
                }});
            }
        }
    }

    size_t palette_size = unique_yuvs.size();
    if (palette_size == 0) return;

    // Create image: 1 row, N columns, RGB format
    std::vector<uint8_t> image_data(palette_size * 3);
    size_t idx = 0;

    for (const auto& yuv : unique_yuvs) {
        uint8_t r, g, b;

        //r = yuv[0]; g = yuv[1]; b = yuv[2];
        YUVtoRGB(yuv[0], yuv[1], yuv[2], r, g, b);
        image_data[idx++] = r;
        image_data[idx++] = g;
        image_data[idx++] = b;
    }

    spdlog::info("exporting color pallete");

    // Write PNG (1px high, palette_size wide)
    stbi_write_png(filename, palette_size, 1, 3, image_data.data(), palette_size * 3);
}
#endif 




#ifdef AAA 
/**
 * @brief GeomOctree::toDAG Reduces an SVO to a DAG
 * @param iternalCall Whether the function is called internally (only adds extra print)
 */
void octree_builder::to_dag(bool internal_call) {

	if (m_state == STATE_SVO || m_state == STATE_DAG) {
		if (!internal_call) printf("* Transforming SVO -> DAG ... "); fflush(stdout);
	} else {
		printf("ERROR! This is not a SVO!\n");
		return;
	}

	m_octree.m_node_count = 1;

    /** Every index denotes the index of the first duplicate of that node in uniqueNodes. Reset for each level. */
	std::vector<Word> correspondences;
	std::map<octree_node_t, Word> uniqueNodesChecker;
	std::vector<octree_node_t> uniqueNodes;

	//sl::time_point ts = _clock.now();

	 if (!internal_call)
        printf("\n");

    // For every level, starting at the leaves...
	for (unsigned int lev = m_octree.m_levels - 1; lev > 0; --lev) {
        // Clear the lists used to keep track of correspondences etc
		size_t oldLevSize = m_octree.m_data[lev].size();
		uniqueNodes.clear();
		uniqueNodes.shrink_to_fit();
		uniqueNodesChecker.clear();
		correspondences.clear();
		correspondences.resize(oldLevSize);

        // For all nodes in this level...
		for (Word i = 0; i < m_octree.m_data[lev].size(); i++) {
			octree_node_t n = m_octree.m_data[lev][i];
			if (!n.has_children()) continue; // skip empty nodes
            auto k = uniqueNodesChecker.find(n); // find if duplicate

			if (k != uniqueNodesChecker.end()) { // found
                correspondences[i] = (*k).second; // store duplicate node
			}
			else { // !found
                uniqueNodesChecker[n] = (Word)uniqueNodes.size(); // store it as unique node
                correspondences[i] = (Word)uniqueNodes.size(); // the correspondence is this node itself
				uniqueNodes.push_back(n);
			}
		}

		if (!internal_call)
            printf("Reduced level %u from %lu to %lu nodes\n", lev, m_octree.m_data[lev].size(), uniqueNodes.size());

		m_octree.m_data[lev].clear();
		m_octree.m_data[lev].shrink_to_fit();
		uniqueNodes.shrink_to_fit();
        m_octree.m_data[lev] = uniqueNodes; // Replace all SVO nodes with the unique DAG nodes in this level
		m_octree.m_data[lev].shrink_to_fit();
		m_octree.m_node_count += m_octree.m_data[lev].size();
		
        // Update all pointers in the level above
		for (Word i = 0; i < m_octree.m_data[lev-1].size(); i++) {
			octree_node_t * bn = &m_octree.m_data[lev-1][i];
            // For all children...
			for (int j = 0; j < 8; j++) {
                // If this child exists...
                if (bn->has_child(j)) {
                    // Set the child pointer to the unique node that replaced this child
                    bn->children[j] = correspondences[bn->children[j]];

//                    if (lev >= _levels - 1) {
//
//                        // test to see if recursion works. post-test: YES IT DOES. Need to set LEVELS uniform to *2 though
//                        if ((std::rand() % 100) / 100.0 > 0.5) {
//                            bn->children[j] = 0;
//                            bn->childLevels[j] = 1;
//                        }
//                    }
                }
			}
		}
	}

	//_stats.toDAGTime = _clock.now() - ts;
	
	m_state = STATE_DAG;
	//_stats.nNodesDAG = _nNodes;
	//_stats.nNodesLastLevDAG = _data[_levels - 1].size();

	//if (!iternalCall) printf("OK! [%s]\n", sl::human_readable_duration(_stats.toDAGTime).c_str());
}

#endif 

#ifdef AAA 
void octree_builder::to_dag(bool internal_call) {
  //if (m_state == STATE_SVO || m_state == STATE_DAG) 
  //if (m_state != STATE_SVO && m_state != STATE_DAG)
   /// return;

  m_octree.m_node_count = 1;

  std::vector<Word> correspondences;
  std::vector<octree_node_t> unique_nodes;

  std::map<octree_node_t, Word> unique_nodes_checker;

  for (int32_t level = m_octree.m_levels - 1; level > 0; --level) {
    const auto& current_level = m_octree.m_data[level];
    size_t old_size = current_level.size();

    correspondences.resize(old_size);
    unique_nodes.clear();
    unique_nodes_checker.clear();
    unique_nodes.reserve(old_size);

    for (Word i = 0; i < old_size; ++i) {
      const octree_node_t& node = current_level[i];
      if (!node.has_children()) continue;

      auto it = unique_nodes_checker.find(node);
      if (it != unique_nodes_checker.end()) {
        Word existing_idx = it->second;
        octree_node_t& target = unique_nodes[existing_idx];

        // Color-aware merge
        constexpr double MAX_DIFF = 50.0;
        if (std::abs(node.yuv[0] - target.yuv[0]) > MAX_DIFF ||
            std::abs(node.yuv[1] - target.yuv[1]) > MAX_DIFF ||
            std::abs(node.yuv[2] - target.yuv[2]) > MAX_DIFF) {
          // Treat as different due to YUV mismatch
          goto insert_new;
        }

        // Weighted YUV average
        target.references += node.references;
        float w = node.references / (float)target.references;
        float w_inv = 1.0f - w;
        target.yuv[0] = w_inv * target.yuv[0] + w * node.yuv[0];
        target.yuv[1] = w_inv * target.yuv[1] + w * node.yuv[1];
        target.yuv[2] = w_inv * target.yuv[2] + w * node.yuv[2];

        correspondences[i] = existing_idx;
        continue;
      }

    insert_new:
      Word new_index = static_cast<Word>(unique_nodes.size());
      correspondences[i] = new_index;
      unique_nodes_checker[node] = new_index;
      unique_nodes.push_back(node);
    }

    // Replace current level with deduplicated nodes
    m_octree.m_data[level] = std::move(unique_nodes);
    m_octree.m_node_count += m_octree.m_data[level].size();

    // Patch parent pointers
    for (Word i = 0; i < m_octree.m_data[level - 1].size(); ++i) {
      octree_node_t& parent = m_octree.m_data[level - 1][i];
      for (int j = 0; j < 8; ++j) {
        if (parent.has_child(j))
          parent.children[j] = correspondences[parent.children[j]];
      }
    }
  }

  m_state = STATE_DAG;
  //export_color_palette("test.png");
}

#endif 




void octree_builder::to_dag(bool verbose)
  {
    if (!verbose)
      // Convert to all octrees into DAGs that point together, but have different root
      std::cout << "- Building DAGs" << std::endl;

    m_octree.m_node_count = 1;

    std::vector<uint32_t> correspondences;
    std::map<octree_node_t, uint32_t> unique_nodes_checker;
    std::vector<octree_node_t> unique_nodes;

    // For every level, starting at the leaves...
    for (uint32_t lev = m_octree.m_levels - 1; lev > 0; --lev) 
    {
      // Clear the lists used to keep track of correspondences etc
      size_t old_lev_size = m_octree.m_data[lev].size();
      unique_nodes.clear();
      unique_nodes.shrink_to_fit();
      unique_nodes_checker.clear();
      correspondences.clear();
      correspondences.resize(old_lev_size);

      // For all nodes in this level...
      for (uint32_t i = 0; i < m_octree.m_data[lev].size(); i++) 
      {
        octree_node_t n = m_octree.m_data[lev][i];
        if (!n.has_children()) continue; // skip empty nodes
          
        auto k = unique_nodes_checker.find(n); // find if duplicate

        if (k != unique_nodes_checker.end()) 
        { // found
          correspondences[i] = (*k).second; // store duplicate node
        }
        else 
        { // !found
          unique_nodes_checker[n] = (uint32_t)unique_nodes.size(); // store it as unique node
          correspondences[i] = (uint32_t)unique_nodes.size(); // the correspondence is this node itself
          unique_nodes.push_back(n);
        }
      }

      if (!verbose)
        printf("Reduced level %u from %lu to %lu nodes\n", lev, m_octree.m_data[lev].size(), unique_nodes.size());

      m_octree.m_data[lev].clear();
      m_octree.m_data[lev].shrink_to_fit();
      unique_nodes.shrink_to_fit();
      m_octree.m_data[lev] = unique_nodes; // Replace all SVO nodes with the unique DAG nodes in this level
      m_octree.m_data[lev].shrink_to_fit();
      m_octree.m_node_count += m_octree.m_data[lev].size();
        
      // Update all pointers in the level above
      for (uint32_t i = 0; i < m_octree.m_data[lev-1].size(); i++) 
      {
        octree_node_t* bn = &m_octree.m_data[lev-1][i];
          
        // For all children...
        for (int j = 0; j < 8; j++) 
        {
          // If this child exists...
          if (bn->has_child(j)) 
          {
            // Set the child pointer to the unique node that replaced this child
            bn->children[j] = correspondences[bn->children[j]];
          }
        }
      }
    }

    m_octree.m_state = STATE_DAG;
    //m_stats.nNodesDAG = _nNodes;
	  //m_stats.nNodesLastLevDAG = _data[_levels - 1].size();
  }






#ifdef AAA 

void octree_builder::to_dag(bool verbose)
{
    if (!verbose)
        std::cout << "- Building DAGs" << std::endl;

    m_octree.m_node_count = 1;

    std::vector<uint32_t> correspondences;
    std::map<octree_node_t, uint32_t> unique_nodes_checker;
    std::vector<octree_node_t> unique_nodes;

    // Walk levels bottom-up (leaf → root)
    for (uint32_t lev = m_octree.m_levels - 1; lev > 0; --lev)
    {
        size_t old_lev_size = m_octree.m_data[lev].size();

        unique_nodes.clear();
        unique_nodes.shrink_to_fit();
        unique_nodes_checker.clear();

        correspondences.clear();
        correspondences.resize(old_lev_size);

        // Process nodes in this level
        for (uint32_t i = 0; i < old_lev_size; i++)
        {
            octree_node_t const& n = m_octree.m_data[lev][i];
            if (!n.has_children()) continue;

            auto it = unique_nodes_checker.find(n);

            if (it != unique_nodes_checker.end())
            {
                // Found existing identical node (including color!)
                correspondences[i] = it->second;
            }
            else
            {
                // New unique node
                uint32_t index = (uint32_t)unique_nodes.size();
                unique_nodes_checker[n] = index;
                correspondences[i] = index;
                unique_nodes.push_back(n);
            }
        }

        if (!verbose)
            printf("Reduced level %u from %lu to %lu nodes\n",
                lev, old_lev_size, unique_nodes.size());

        // Replace SVO nodes with the deduped DAG nodes
        m_octree.m_data[lev] = std::move(unique_nodes);
        m_octree.m_node_count += m_octree.m_data[lev].size();

        // Rewrite parent pointers
        for (uint32_t i = 0; i < m_octree.m_data[lev - 1].size(); i++)
        {
            auto& parent = m_octree.m_data[lev - 1][i];

            for (int j = 0; j < 8; j++)
            {
                if (parent.has_child(j))
                    parent.children[j] = correspondences[parent.children[j]];
            }
        }
    }

    m_state = STATE_DAG;
}

#endif 





/**
 * @brief GeomOctree::invertInvs Unsets mirror bits for axis' that are invariant for child nodes
 * @param n
 * @param lev
 * @param inX
 * @param inY
 * @param inZ

void octree_builder::invert_invs(octree_node_t& n, int lev, bool in_x, bool in_y, bool in_z) 
{
  for (int i = 0; i < 8; ++i) 
  {
    if (n.has_child_ptr(i)) 
    {
      octree_node_t& nc = m_octree.m_data[lev + 1][n.children[i]];
      if (in_x && nc.is_axis_invariant(0)) n.unset_child_mirrored(0, i);
      if (in_y && nc.is_axis_invariant(1)) n.unset_child_mirrored(1, i);
      if (in_z && nc.is_axis_invariant(2)) n.unset_child_mirrored(2, i);
    }
  }
}
 */
/*
void octree_builder::invert_invs(octree_node_t& n, int lev, bool in_x, bool in_y, bool in_z) 
{
    for (int i = 0; i < 8; ++i) 
    {
        if (!n.has_child_ptr(i)) continue;

        octree_node_t& child = m_octree.m_data[lev + 1][n.children[i]];

        // Remove mirrored flags along any invariant axis of the child
        if (in_x && (child.is_invariant(octree_node_t::INV_X) || 
                     child.is_invariant(octree_node_t::INV_XY) || 
                     child.is_invariant(octree_node_t::INV_XZ) ||
                     child.is_invariant(octree_node_t::INV_XYZ))) 
            n.unset_child_mirrored(0, i);

        if (in_y && (child.is_invariant(octree_node_t::INV_Y) || 
                     child.is_invariant(octree_node_t::INV_XY) || 
                     child.is_invariant(octree_node_t::INV_YZ) ||
                     child.is_invariant(octree_node_t::INV_XYZ))) 
            n.unset_child_mirrored(1, i);

        if (in_z && (child.is_invariant(octree_node_t::INV_Z) || 
                     child.is_invariant(octree_node_t::INV_XZ) || 
                     child.is_invariant(octree_node_t::INV_YZ) ||
                     child.is_invariant(octree_node_t::INV_XYZ))) 
            n.unset_child_mirrored(2, i);
    }
}
*/


/*
Improving Symmetry-Aware SVDAG
In the original work [Villanueva et al. 2016], the authors assume that the
invariance to symmetry along the x, y, or z axes is independent, 
and thus a 3-bit mask M = {mx, my, mz} is sufficient to encode all invariances. 
However, while an invariance along, for example, the x and y axes implies xy 
invariance, the opposite does not always hold. The right/bottom example given 
in Figure 4 illustrates a grid invariant under xy, but not under x or y symmetry. 
This type of invariance is currently missed by the original SSVDAG method [Villanueva et al. 2016], 
which leads to an increase in the number of inner nodes. This issue can be easily remedied using a 7-bit mask to store all invariance (x, y, z, xy, yz, xz, xyz). 
We found that this has an impact on the compression ratio of SSVDAG (Table 2).
*/

void octree_builder::invert_invs(octree_node_t& n, int lev, bool in_x, bool in_y, bool in_z) 
{
    // For each child, remove mirror bits if child is invariant along that axis
    for (int i = 0; i < 8; ++i) 
    {
        if (!n.has_child_ptr(i)) continue;

        octree_node_t& nc = m_octree.m_data[lev + 1][n.children[i]];

        if (in_x && nc.get_invariant_bit(0)) n.unset_child_mirror_bit(0, i);
        if (in_y && nc.get_invariant_bit(1)) n.unset_child_mirror_bit(1, i);
        if (in_z && nc.get_invariant_bit(2)) n.unset_child_mirror_bit(2, i);
    }
}


#ifdef AAaA
void octree_builder::to_sdag(bool internal_call, bool skip_symmetry) 
{
    if (!internal_call) 
    {
        switch (m_state) {
            case STATE_SVO: spdlog::info("* Transforming SVO -> SDAG..."); break;
            case STATE_DAG: spdlog::info("* Transforming DAG -> SDAG..."); break;
            default: spdlog::error("ERROR! This is not a DAG or SDAG!"); return;
        }
    }

    struct mirrored_node_t 
    {
        mirrored_node_t() : mirror_x(false), mirror_y(false), mirror_z(false), id(0) {}
        mirrored_node_t(bool mX, bool mY, bool mZ, Word id) 
            : mirror_x(mX), mirror_y(mY), mirror_z(mZ), id(id) {}

        bool mirror_x, mirror_y, mirror_z;
        Word id;
    };

    std::vector<mirrored_node_t> correspondences;
    std::map<octree_node_t, Word> unique_nodes_checker;
    std::vector<octree_node_t> unique_nodes;

    m_octree.m_node_count = 0;

    for (unsigned int lev = m_octree.m_levels - 1; lev > 0; lev--) 
    {
        unique_nodes.clear();
        unique_nodes_checker.clear();
        correspondences.resize(m_octree.m_data[lev].size());

        for (Word i = 0; i < m_octree.m_data[lev].size(); i++) 
        {
            octree_node_t n = m_octree.m_data[lev][i];
            if (!n.has_children()) continue;

            if (skip_symmetry) 
            { 
                unique_nodes_checker[n] = (Word)unique_nodes.size();
                correspondences[i] = mirrored_node_t(false, false, false, (Word)unique_nodes.size());
                unique_nodes.push_back(n);
                continue;
            }

            // --- Compute invariance mask ---
            auto set_inv_if_mirror = [&](int bit, bool mx, bool my, bool mz) {
                if (n == n.mirror(mx, my, mz)) n.set_invariant_bit(bit);
                else n.unset_invariant_bit(bit);
            };

            set_inv_if_mirror(octree_node_t::INV_X,   true,  false, false);
            set_inv_if_mirror(octree_node_t::INV_Y,   false, true,  false);
            set_inv_if_mirror(octree_node_t::INV_Z,   false, false, true);
            set_inv_if_mirror(octree_node_t::INV_XY,  true,  true,  false);
            set_inv_if_mirror(octree_node_t::INV_YZ,  false, true,  true);
            set_inv_if_mirror(octree_node_t::INV_XZ,  true,  false, true);
            set_inv_if_mirror(octree_node_t::INV_XYZ, true,  true,  true);

            // --- Generate mirrored variants ---
            std::vector<std::tuple<octree_node_t, bool, bool, bool>> mirrors = {
                { n.mirror(true, false, false),   true,  false, false },
                { n.mirror(false, true, false),   false, true,  false },
                { n.mirror(false, false, true),   false, false, true },
                { n.mirror(true, true, false),    true,  true,  false },
                { n.mirror(true, false, true),    true,  false, true },
                { n.mirror(false, true, true),    false, true,  true },
                { n.mirror(true, true, true),     true,  true,  true }
            };

            // --- Apply child invariance corrections ---
            if (lev < m_octree.m_levels - 1) 
            {
                for (auto& [mir, mx, my, mz] : mirrors) 
                    invert_invs(mir, lev, mx, my, mz);
            }

            // --- Find correspondence ---
            mirrored_node_t mn;
            bool found = false;

            auto find_correspondence = [&](const octree_node_t& node) -> bool {
                auto it = unique_nodes_checker.find(node);
                if (it != unique_nodes_checker.end()) 
                {
                    mn = mirrored_node_t(false, false, false, it->second);
                    return true;
                }
                return false;
            };

            if (find_correspondence(n)) found = true;
            else
            {
                for (auto& [mir, mx, my, mz] : mirrors) 
                {
                    if (find_correspondence(mir))
                    {
                        mn = mirrored_node_t(mx, my, mz, mn.id);
                        found = true;
                        break;
                    }
                }
            }

            if (!found)
            {
                // New unique node: just copy RGB directly
                mn = mirrored_node_t(false, false, false, (Word)unique_nodes.size());
                unique_nodes_checker[n] = mn.id;
                unique_nodes.push_back(n);
            }
            else
            {
                // Merge colors weighted by references
                octree_node_t &existing = unique_nodes[mn.id];
                float w_total = float(existing.references + n.references);
                for (int c = 0; c < 3; ++c)
                    existing.yuv[c] = (existing.yuv[c] * existing.references + n.yuv[c] * n.references) / w_total;
                existing.references += n.references;
            }

            correspondences[i] = mn;
        }

        // Replace level with reduced nodes
        m_octree.m_data[lev] = unique_nodes;
        m_octree.m_data[lev].shrink_to_fit();
        m_octree.m_node_count += (uint32_t)m_octree.m_data[lev].size();

        // Update parents
        for (Word i = 0; i < m_octree.m_data[lev - 1].size(); i++) 
        {
            octree_node_t &parent = m_octree.m_data[lev - 1][i];
            for (Word j = 0; j < 8; j++) 
            {
                if (parent.has_child_ptr(j)) 
                {
                    mirrored_node_t mn = correspondences[parent.children[j]];
                    parent.children[j] = mn.id;
                    if (mn.mirror_x) parent.set_child_mirror_bit(0, j);
                    if (mn.mirror_y) parent.set_child_mirror_bit(1, j);
                    if (mn.mirror_z) parent.set_child_mirror_bit(2, j);

                    // Propagate child RGB to parent
                    const auto& child = m_octree.m_data[lev][mn.id];
                    for (int c = 0; c < 3; ++c)
                        parent.yuv[c] = child.yuv[c];
                }
            }
        }
    }

    m_state = STATE_SDAG;
}

#endif 

#ifdef AAA 

void octree_builder::to_sdag(bool internal_call, bool skip_symmetry) 
{
    if (!internal_call) 
    {
        switch (m_state) {
            case STATE_SVO: spdlog::info("* Transforming SVO -> SDAG..."); break;
            case STATE_DAG: spdlog::info("* Transforming DAG -> SDAG..."); break;
            default: spdlog::error("ERROR! This is not a DAG or SDAG!"); return;
        }
    }

    struct mirrored_node_t 
    {
        mirrored_node_t() : mirror_x(false), mirror_y(false), mirror_z(false), id(0) {}
        mirrored_node_t(bool mX, bool mY, bool mZ, Word id) 
            : mirror_x(mX), mirror_y(mY), mirror_z(mZ), id(id) {}
        bool mirror_x, mirror_y, mirror_z;
        Word id;
    };

    std::vector<mirrored_node_t> correspondences;
    std::map<octree_node_t, Word> unique_nodes_checker;
    std::vector<octree_node_t> unique_nodes;

    m_octree.m_node_count = 0;

    for (unsigned int lev = m_octree.m_levels - 1; lev > 0; lev--) 
    {
        unique_nodes.clear();
        unique_nodes_checker.clear();
        correspondences.resize(m_octree.m_data[lev].size());

        for (Word i = 0; i < m_octree.m_data[lev].size(); i++) 
        {
            octree_node_t n = m_octree.m_data[lev][i];
            if (!n.has_children()) continue;

            if (skip_symmetry) 
            { 
                unique_nodes_checker[n] = (Word)unique_nodes.size();
                correspondences[i] = mirrored_node_t(false, false, false, (Word)unique_nodes.size());
                unique_nodes.push_back(n);
                continue;
            }

            // Compute invariance bits
            auto set_inv_if_mirror = [&](int bit, bool mx, bool my, bool mz) {
                if (n == n.mirror(mx, my, mz)) n.set_invariant_bit(bit);
                else n.unset_invariant_bit(bit);
            };
            set_inv_if_mirror(octree_node_t::INV_X,   true,  false, false);
            set_inv_if_mirror(octree_node_t::INV_Y,   false, true,  false);
            set_inv_if_mirror(octree_node_t::INV_Z,   false, false, true);
            set_inv_if_mirror(octree_node_t::INV_XY,  true,  true,  false);
            set_inv_if_mirror(octree_node_t::INV_YZ,  false, true,  true);
            set_inv_if_mirror(octree_node_t::INV_XZ,  true,  false, true);
            set_inv_if_mirror(octree_node_t::INV_XYZ, true,  true,  true);

            // Generate mirrored variants
            std::vector<std::tuple<octree_node_t,bool,bool,bool>> mirrors = {
                { n.mirror(true,false,false), true,false,false },
                { n.mirror(false,true,false), false,true,false },
                { n.mirror(false,false,true), false,false,true },
                { n.mirror(true,true,false),  true,true,false },
                { n.mirror(true,false,true),  true,false,true },
                { n.mirror(false,true,true),  false,true,true },
                { n.mirror(true,true,true),   true,true,true }
            };

            // Apply child invariance corrections for non-leaf nodes
            if (lev < m_octree.m_levels - 1)
            {
                for (auto& [mir, mx, my, mz] : mirrors)
                    invert_invs(mir, lev, mx, my, mz);
            }

            mirrored_node_t mn;
            bool found = false;

            auto find_correspondence = [&](const octree_node_t &node) -> bool {
                auto it = unique_nodes_checker.find(node);
                if (it != unique_nodes_checker.end()) 
                {
                    mn = mirrored_node_t(false,false,false,it->second);
                    return true;
                }
                return false;
            };

            // Check canonical first
            if (find_correspondence(n)) found = true;
            else
            {
                // Check mirrored nodes
                for (auto& [mir, mx, my, mz] : mirrors)
                {
                    if (find_correspondence(mir))
                    {
                        mn = mirrored_node_t(mx,my,mz,mn.id);
                        found = true;
                        break;
                    }
                }
            }

            if (!found)
            {
                // New unique node
                mn = mirrored_node_t(false,false,false,(Word)unique_nodes.size());
                unique_nodes_checker[n] = mn.id;
                unique_nodes.push_back(n);
            }
            else
            {
                // Merge colors, but swap child colors according to mirroring
                octree_node_t &existing = unique_nodes[mn.id];
                octree_node_t n_swapped = n;

                // Apply child mirroring
                if (mn.mirror_x) for (int c = 0; c < 3; ++c) std::swap(n_swapped.yuv[c*8 + 0], n_swapped.yuv[c*8 + 1]);
                if (mn.mirror_y) for (int c = 0; c < 3; ++c) std::swap(n_swapped.yuv[c*8 + 2], n_swapped.yuv[c*8 + 3]);
                if (mn.mirror_z) for (int c = 0; c < 3; ++c) std::swap(n_swapped.yuv[c*8 + 4], n_swapped.yuv[c*8 + 5]);
                
                float w_total = float(existing.references + n_swapped.references);
                for (int c = 0; c < 3; ++c)
                    existing.yuv[c] = (existing.yuv[c] * existing.references + n_swapped.yuv[c] * n_swapped.references) / w_total;
                existing.references += n_swapped.references;
            }

            correspondences[i] = mn;
        }

        // Replace current level with reduced nodes
        m_octree.m_data[lev] = unique_nodes;
        m_octree.m_data[lev].shrink_to_fit();
        m_octree.m_node_count += (uint32_t)m_octree.m_data[lev].size();

        // Update parent pointers in level above
        for (Word i = 0; i < m_octree.m_data[lev-1].size(); i++) 
        {
            octree_node_t &parent = m_octree.m_data[lev-1][i];
            for (Word j = 0; j < 8; j++) 
            {
                if (parent.has_child_ptr(j)) 
                {
                    mirrored_node_t mn = correspondences[parent.children[j]];
                    parent.children[j] = mn.id;
                    if (mn.mirror_x) parent.set_child_mirror_bit(0,j);
                    if (mn.mirror_y) parent.set_child_mirror_bit(1,j);
                    if (mn.mirror_z) parent.set_child_mirror_bit(2,j);
                }
            }
        }
    }

    m_state = STATE_SDAG;
}
#endif 


#ifdef WORKGING
void octree_builder::to_sdag(bool internal_call, bool skip_symmetry) 
{
    if (!internal_call) 
    {
        switch (m_state) {
            case STATE_SVO: spdlog::info("* Transforming SVO -> SDAG..."); break;
            case STATE_DAG: spdlog::info("* Transforming DAG -> SDAG..."); break;
            default: spdlog::error("ERROR! This is not a DAG or SDAG!"); return;
        }
    }

    struct mirrored_node_t 
    {
        mirrored_node_t() : mirror_x(false), mirror_y(false), mirror_z(false), id(0) {}
        mirrored_node_t(bool mX, bool mY, bool mZ, Word id) 
            : mirror_x(mX), mirror_y(mY), mirror_z(mZ), id(id) {}

        bool mirror_x, mirror_y, mirror_z;
        Word id;
    };

    std::vector<mirrored_node_t> correspondences;
    std::map<octree_node_t, Word> unique_nodes_checker;
    std::vector<octree_node_t> unique_nodes;

    m_octree.m_node_count = 0;

    // Start from leaves and go up
    for (unsigned int lev = m_octree.m_levels - 1; lev > 0; lev--) 
    {
        unique_nodes.clear();
        unique_nodes_checker.clear();
        correspondences.resize(m_octree.m_data[lev].size());

        for (Word i = 0; i < m_octree.m_data[lev].size(); i++) 
        {
            octree_node_t n = m_octree.m_data[lev][i];
            if (!n.has_children()) continue;

            if (skip_symmetry) 
            { 
                // Pointer compression only
                unique_nodes_checker[n] = (Word)unique_nodes.size();
                correspondences[i] = mirrored_node_t(false, false, false, (Word)unique_nodes.size());
                unique_nodes.push_back(n);
                continue;
            }

            // --- Compute 7-bit invariance mask ---
            auto set_inv_if_mirror = [&](int bit, bool mx, bool my, bool mz) {
                if (n == n.mirror(mx, my, mz)) n.set_invariant_bit(bit);
                else n.unset_invariant_bit(bit);
            };

            set_inv_if_mirror(octree_node_t::INV_X,   true,  false, false);
            set_inv_if_mirror(octree_node_t::INV_Y,   false, true,  false);
            set_inv_if_mirror(octree_node_t::INV_Z,   false, false, true);
            set_inv_if_mirror(octree_node_t::INV_XY,  true,  true,  false);
            set_inv_if_mirror(octree_node_t::INV_YZ,  false, true,  true);
            set_inv_if_mirror(octree_node_t::INV_XZ,  true,  false, true);
            set_inv_if_mirror(octree_node_t::INV_XYZ, true,  true,  true);

            // --- Generate mirrored variants ---
            std::vector<std::tuple<octree_node_t, bool, bool, bool>> mirrors = {
                { n.mirror(true, false, false),   true,  false, false },
                { n.mirror(false, true, false),   false, true,  false },
                { n.mirror(false, false, true),   false, false, true },
                { n.mirror(true, true, false),    true,  true,  false },
                { n.mirror(true, false, true),    true,  false, true },
                { n.mirror(false, true, true),    false, true,  true },
                { n.mirror(true, true, true),     true,  true,  true }
            };

            // --- Apply child invariance corrections ---
            if (lev < m_octree.m_levels - 1) 
            {
                for (auto& [mir, mx, my, mz] : mirrors) 
                {
                    invert_invs(mir, lev, mx, my, mz);
                }
            }

            // --- Find correspondence in unique_nodes_checker ---
            mirrored_node_t mn;
            bool found = false;

            auto find_correspondence = [&](const octree_node_t& node) -> bool {
                auto it = unique_nodes_checker.find(node);
                if (it != unique_nodes_checker.end()) 
                {
                    mn = mirrored_node_t(false, false, false, it->second);
                    return true;
                }
                return false;
            };

            if (find_correspondence(n)) found = true;
            else
            {
                for (auto& [mir, mx, my, mz] : mirrors) 
                {
                    if (find_correspondence(mir))
                    {
                        mn = mirrored_node_t(mx, my, mz, mn.id);
                        found = true;
                        break;
                    }
                }
            }

            if (!found)
            {
                // New unique node
                mn = mirrored_node_t(false, false, false, (Word)unique_nodes.size());
                unique_nodes_checker[n] = mn.id;
                unique_nodes.push_back(n);
            }

            correspondences[i] = mn;
        }

        // Replace current level with reduced nodes
        m_octree.m_data[lev] = unique_nodes;
        m_octree.m_data[lev].shrink_to_fit();
        m_octree.m_node_count += (uint32_t)m_octree.m_data[lev].size();

        // Update parent pointers in level above
        for (Word i = 0; i < m_octree.m_data[lev - 1].size(); i++) 
        {
            octree_node_t &parent = m_octree.m_data[lev - 1][i];
            for (Word j = 0; j < 8; j++) 
            {
                if (parent.has_child_ptr(j)) 
                {
                    mirrored_node_t mn = correspondences[parent.children[j]];
                    parent.children[j] = mn.id;
                    if (mn.mirror_x) parent.set_child_mirror_bit(0, j);
                    if (mn.mirror_y) parent.set_child_mirror_bit(1, j);
                    if (mn.mirror_z) parent.set_child_mirror_bit(2, j);
                }
            }
        }
    }

    m_state = STATE_SDAG;
}
#endif 



void octree_builder::to_sdag(bool internal_call, bool skip_symmetry) 
{
  if (!internal_call) 
  {
    if (m_octree.m_state == STATE_SVO) 
    {
      spdlog::info("* Transforming SVO -> SDAG (not best way)... ");
    }
    else if (m_octree.m_state == STATE_DAG) 
    {
      spdlog::info("* Transforming DAG -> SDAG (normal)... ");
    }
    else 
    {
      spdlog::error("ERROR! This is not a DAG or SDAG!");
      return;
    }
  }

  struct mirrored_node_t 
  {
    mirrored_node_t() 
    : mirror_x(false), 
      mirror_y(false), 
      mirror_z(false), 
      id(0) {}

    mirrored_node_t(bool mX, bool mY, bool mZ, Word id) 
    : mirror_x(mX), 
      mirror_y(mY), 
      mirror_z(mZ), 
      id(id) {}

    bool mirror_x, mirror_y, mirror_z;
    Word id;
  };

  std::vector<mirrored_node_t> correspondences;
  std::map<octree_node_t, Word> unique_nodes_checker;
  std::vector<octree_node_t> unique_nodes;

  m_octree.m_node_count = 0;

  //if (!internal_call) 
    //m_clock = std::chrono::steady_clock::now();

  // For every level, starting at the leaves...
  for (unsigned int lev = m_octree.m_levels - 1; lev > 0; lev--) 
  {
    // Clear the lists used to keep track of correspondeces etc
    unsigned int old_lev_size = (unsigned int)m_octree.m_data[lev].size();
    unique_nodes.clear();
    unique_nodes_checker.clear();
    correspondences.resize(old_lev_size);

    // For each node in this level...
    for (Word i = 0; i < m_octree.m_data[lev].size(); i++) 
    {
      octree_node_t n = m_octree.m_data[lev][i];
      if (!n.has_children()) 
        continue; // skip empty nodes

      if (skip_symmetry) 
      { 
        // Used when we only want pointer compression
        unique_nodes_checker[n] = (Word)unique_nodes.size();
        correspondences[i] = mirrored_node_t(false, false, false, Word(unique_nodes.size()));
        unique_nodes.push_back(n);
        continue;
      }

      // Check invariances
      if (n == n.mirror(true, false, false)) n.set_axis_invariant(0);
      if (n == n.mirror(false, true, false)) n.set_axis_invariant(1);
      if (n == n.mirror(false, false, true)) n.set_axis_invariant(2);

      // Create mirrored versions of this node
      octree_node_t ni_x   = n.mirror(true, false, false);
      octree_node_t ni_y   = n.mirror(false, true, false);
      octree_node_t ni_z   = n.mirror(false, false, true);
      octree_node_t ni_xy  = ni_x.mirror(false, true, false);
      octree_node_t ni_xz  = ni_x.mirror(false, false, true);
      octree_node_t ni_yz  = ni_y.mirror(false, false, true);
      octree_node_t ni_xyz = ni_xy.mirror(false, false, true);

      // If a child is invariant on an axis, this removes the mirror bit there
      if (lev < (m_octree.m_levels - 1)) 
      {
        invert_invs(ni_x, lev, true, false, false);
        invert_invs(ni_y, lev, false, true, false);
        invert_invs(ni_z, lev, false, false, true);
        invert_invs(ni_xy, lev, true, true, false);
        invert_invs(ni_xz, lev, true, false, true);
        invert_invs(ni_yz, lev, false, true, true);
        invert_invs(ni_xyz, lev, true, true, true);
      }

      // Find a correspondence of this node or any of its mirrored copies
      std::map<octree_node_t, uint32_t>::iterator it;
      if ((it = unique_nodes_checker.find(n)) != unique_nodes_checker.end()) 
      {
        correspondences[i] = mirrored_node_t(false, false, false, (*it).second);
      }
      else if ((it = unique_nodes_checker.find(ni_x)) != unique_nodes_checker.end()) 
      {
        correspondences[i] = mirrored_node_t(true, false, false, (*it).second);
      }
      else if ((it = unique_nodes_checker.find(ni_y)) != unique_nodes_checker.end()) 
      {
        correspondences[i] = mirrored_node_t(false, true, false, (*it).second);
      }
      else if ((it = unique_nodes_checker.find(ni_z)) != unique_nodes_checker.end()) 
      {
        correspondences[i] = mirrored_node_t(false, false, true, (*it).second);
      }
      else if ((it = unique_nodes_checker.find(ni_xy)) != unique_nodes_checker.end()) 
      {
        correspondences[i] = mirrored_node_t(true, true, false, (*it).second);
      }
      else if ((it = unique_nodes_checker.find(ni_xz)) != unique_nodes_checker.end()) 
      {
        correspondences[i] = mirrored_node_t(true, false, true, (*it).second);
      }
      else if ((it = unique_nodes_checker.find(ni_yz)) != unique_nodes_checker.end()) 
      {
        correspondences[i] = mirrored_node_t(false, true, true, (*it).second);
      }
      else if ((it = unique_nodes_checker.find(ni_xyz)) != unique_nodes_checker.end()) 
      {
        correspondences[i] = mirrored_node_t(true, true, true, (*it).second);
      }
      else 
      { // no correspondence found, so add as unique node
        unique_nodes_checker[n] = (Word)unique_nodes.size();
        correspondences[i] = mirrored_node_t(false, false, false, Word(unique_nodes.size()));
        unique_nodes.push_back(n);
      }
    }
    // Replace previous nodes on this level as the reduced set of symmetrically unique nodes
    m_octree.m_data[lev].clear();
    m_octree.m_data[lev] = unique_nodes;
    m_octree.m_data[lev].shrink_to_fit();
    m_octree.m_node_count += m_octree.m_data[lev].size();

    // Update all pointers in the level above
    for (Word i = 0; i < m_octree.m_data[lev - 1].size(); i++) 
    {
      octree_node_t &n = m_octree.m_data[lev - 1][i];
      for (Word j = 0; j < 8; j++) 
      {
        if (n.has_child_ptr(j)) 
        {
          // Set the child pointer to the unique node that replaced this child
          mirrored_node_t mn = correspondences[n.children[j]];
          n.children[j] = mn.id;
          if (mn.mirror_x) n.set_child_mirrored(0, j);
          if (mn.mirror_y) n.set_child_mirrored(1, j);
          if (mn.mirror_z) n.set_child_mirrored(2, j);
        }
      }
    }
  }

  /*
  if (!internal_call) 
    m_stats.to_sdag_time = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - m_clock);
  m_stats.sdag_node_count = m_n_nodes;
  */
  m_octree.m_state = STATE_SDAG;
  
#if 0 // DEGUG HOW MUCH MIRRORED NODES THERE ARE
  for (int lev = 0; lev < _maxLevel; ++lev) {
    int sCount = 0;
    for (int i = 0; i < _svoLevelsHDD[lev]->size(); ++i) {
      BuildNode bn = _svoLevelsHDD[lev]->item(i);
      if (bn.mirroredX != 0 || bn.mirroredY != 0 || bn.mirroredZ != 0) sCount++;
    }
    printf("LEVEL %d :\t %d nodes with some symm flag\n", lev, sCount);
  }
#endif
  //if(!internal_call) 
  //  spdlog::info("OK! [{}]", std::chrono::duration_cast<std::chrono::microseconds>(m_stats.to_sdag_time).count());
}



#ifdef AA 

void octree_builder::to_sdag(bool internal_call, bool skip_symmetry) 
{
    if (!internal_call) 
    {
        switch (m_state) 
        {
            case STATE_SVO:
                spdlog::info("* Transforming SVO -> SDAG (not best way)... ");
                break;
            case STATE_DAG:
                spdlog::info("* Transforming DAG -> SDAG (normal)... ");
                break;
            default:
                spdlog::error("ERROR! This is not a DAG or SDAG!");
                return;
        }
    }

    struct mirrored_node_t 
    {
        mirrored_node_t() : mirror_x(false), mirror_y(false), mirror_z(false), id(0) {}
        mirrored_node_t(bool mx, bool my, bool mz, Word id) : mirror_x(mx), mirror_y(my), mirror_z(mz), id(id) {}
        bool mirror_x, mirror_y, mirror_z;
        Word id;
    };

    std::vector<mirrored_node_t> correspondences;
    std::map<octree_node_t, Word> unique_nodes_checker;
    std::vector<octree_node_t> unique_nodes;

    m_octree.m_node_count = 0;

    for (int lev = int(m_octree.m_levels) - 1; lev > 0; --lev) 
    {
        size_t old_lev_size = m_octree.m_data[lev].size();
        unique_nodes.clear();
        unique_nodes_checker.clear();
        correspondences.resize(old_lev_size);

        for (Word i = 0; i < old_lev_size; ++i) 
        {
            octree_node_t &n = m_octree.m_data[lev][i];
            if (!n.has_children()) continue; // skip empty nodes

            if (skip_symmetry) 
            {
                unique_nodes_checker[n] = Word(unique_nodes.size());
                correspondences[i] = mirrored_node_t(false, false, false, Word(unique_nodes.size()));
                unique_nodes.push_back(n);
                continue;
            }

            // Check all axis invariances
// Check all axis invariances
static const std::tuple<bool, bool, bool, octree_node_t::invariance> axis_combos[] = {
    {true, false, false, octree_node_t::INV_X},
    {false, true, false, octree_node_t::INV_Y},
    {false, false, true, octree_node_t::INV_Z},
    {true, true, false, octree_node_t::INV_XY},
    {true, false, true, octree_node_t::INV_XZ},
    {false, true, true, octree_node_t::INV_YZ},
    {true, true, true, octree_node_t::INV_XYZ}
};

for (auto &[mx, my, mz, inv_flag] : axis_combos)
{
    if (n == n.mirror(mx, my, mz))
        n.set_invariant(static_cast<octree_node_t::invariance>(inv_flag));
}


        // Find existing mirrored correspondence
bool found = false;
for (uint8_t mx = 0; mx <= 1 && !found; ++mx)
for (uint8_t my = 0; my <= 1 && !found; ++my)
for (uint8_t mz = 0; mz <= 1 && !found; ++mz)
{
    octree_node_t mirrored = n.mirror(mx, my, mz);

    auto it = unique_nodes_checker.find(mirrored);
    if (it != unique_nodes_checker.end()) 
    {
        correspondences[i] = mirrored_node_t(mx, my, mz, it->second);
        found = true;
    }
}

if (!found) 
{
    correspondences[i] = mirrored_node_t(false, false, false, Word(unique_nodes.size()));
    unique_nodes_checker[n] = Word(unique_nodes.size());
    unique_nodes.push_back(n);
}

        }

        // Replace previous nodes with reduced unique nodes
        m_octree.m_data[lev] = std::move(unique_nodes);
        m_octree.m_node_count += m_octree.m_data[lev].size();

        // Update parent pointers in the level above
        for (auto &parent : m_octree.m_data[lev - 1]) 
        {
            for (Word j = 0; j < 8; ++j) 
            {
                if (parent.has_child_ptr(j)) 
                {
                    const mirrored_node_t &mn = correspondences[parent.children[j]];
                    parent.children[j] = mn.id;
                    if (mn.mirror_x) parent.set_child_mirrored(0, j);
                    if (mn.mirror_y) parent.set_child_mirrored(1, j);
                    if (mn.mirror_z) parent.set_child_mirrored(2, j);
                }
            }
        }

        // Apply child axis invariances
        if (lev < int(m_octree.m_levels) - 1) 
        {
            for (Word i = 0; i < m_octree.m_data[lev].size(); ++i)
            {
                octree_node_t &n = m_octree.m_data[lev][i];
                invert_invs(n, lev, n.is_invariant(octree_node_t::INV_X),
                                  n.is_invariant(octree_node_t::INV_Y),
                                  n.is_invariant(octree_node_t::INV_Z));
            }
        }

            for (auto &n : m_octree.m_data[lev]) {
    for (int i = 0; i < 8; ++i) {
        if (n.has_child_ptr(i)) {
            auto &c = m_octree.m_data[lev+1][n.children[i]];
            assert((!n.is_child_mirrored(0,i) || !c.is_invariant(INV_X)) && "X mirror inconsistent");
        }
    }
}
    }



    m_state = STATE_SDAG;
}
#endif 


void octree_builder::to_sdag_canonical() {

	printf("* Transforming DAG -> SDAG (canonical)... "); fflush(stdout);

	struct mirrored_node_t 
  {
		mirrored_node_t() 
    : mirror_x(false), 
      mirror_y(false), 
      mirror_z(false), 
      id(0) {}

		mirrored_node_t(bool mX, bool mY, bool mZ, Word id) 
    : mirror_x(mX), 
      mirror_y(mY), 
      mirror_z(mZ), 
      id(id) {}

		bool mirror_x, mirror_y, mirror_z;
		Word id;
	};

	std::vector<mirrored_node_t> correspondences;
	std::map<octree_node_t, Word> unique_nodes_checker;
	std::vector<octree_node_t> unique_nodes;

	m_octree.m_node_count = 0;

	//_clock.restart();

	for (unsigned int lev = m_octree.m_levels - 1; lev > 0; lev--) {
		unsigned int oldLevSize = (unsigned int)m_octree.m_data[lev].size();
		unique_nodes.clear();
		unique_nodes_checker.clear();
		correspondences.resize(oldLevSize);

		for (Word i = 0; i < m_octree.m_data[lev].size(); i++) {

			octree_node_t n = m_octree.m_data[lev][i];
			if (!n.has_children()) continue; // skip empty nodes

			// Set invariances
			if (n == n.mirror(true, false, false)) n.set_invariant_bit(0);
			if (n == n.mirror(false, true, false)) n.set_invariant_bit(1);
			if (n == n.mirror(false, false, true)) n.set_invariant_bit(2);

			bool cx, cy, cz;
			octree_node_t nC = n.get_canonical(cx, cy, cz);

			// Check children invariances
			if (lev < (m_octree.m_levels - 1)) invert_invs(nC, lev, cx, cy, cz);

			if (unique_nodes_checker.find(nC) != unique_nodes_checker.end()) {
				correspondences[i] = mirrored_node_t(cx, cy, cz, unique_nodes_checker[nC]);
			} else { // !found
				unique_nodes_checker[nC] = (Word)unique_nodes.size();
				correspondences[i] = mirrored_node_t(cx, cy, cz, Word(unique_nodes.size()));
				unique_nodes.push_back(nC);
			}
		}
		m_octree.m_data[lev].clear();
		m_octree.m_data[lev] = unique_nodes;
		m_octree.m_data[lev].shrink_to_fit();
		m_octree.m_node_count += m_octree.m_data[lev].size();

		for (Word i = 0; i < m_octree.m_data[lev - 1].size(); i++) {
			octree_node_t &n = m_octree.m_data[lev - 1][i];
			for (uint32_t j = 0; j < 8; j++) {
				if (n.has_child_ptr(j)) {
					mirrored_node_t mn = correspondences[n.children[j]];
					n.children[j] = mn.id;
					if (mn.mirror_x) n.set_child_mirrored(0, j);
					if (mn.mirror_y) n.set_child_mirrored(1, j);
					if (mn.mirror_z) n.set_child_mirrored(2, j);
				}
			}
		}
	}

	//_stats.toSDAGTime = _clock.elapsed();
	//_stats.nNodesSDAG = _nNodes;
	m_octree.m_state = STATE_SDAG;

	//printf("OK! [%s]\n", sl::human_readable_duration(_stats.toSDAGTime).c_str());

}

/*

void octree_builder::to_sdag_canonical() 
{
  printf("* Transforming DAG -> SDAG (canonical)... "); fflush(stdout);

  struct mirrored_node_t 
  {
    mirrored_node_t() 
    : mirror_x(false), 
      mirror_y(false), 
      mirror_z(false), 
      id(0) {}

    mirrored_node_t(bool mX, bool mY, bool mZ, Word id) 
    : mirror_x(mX), 
      mirror_y(mY), 
      mirror_z(mZ), 
      id(id) {}
    
    bool mirror_x, mirror_y, mirror_z;
    Word id;
  };

  std::vector<mirrored_node_t> correspondences;
  std::map<octree_node_t, Word> unique_nodes_checker;
  std::vector<octree_node_t> unique_nodes;

  m_octree.m_node_count = 0;

  //m_clock = std::chrono::steady_clock::now();

  for (unsigned int lev = m_octree.m_levels - 1; lev > 0; lev--) 
  {
    unsigned int old_lev_size = (unsigned int)m_octree.m_data[lev].size();
    unique_nodes.clear();
    unique_nodes_checker.clear();
    correspondences.resize(old_lev_size);

    for (Word i = 0; i < m_octree.m_data[lev].size(); i++) 
    {
      octree_node_t n = m_octree.m_data[lev][i];
      if (!n.has_children()) 
        continue; // skip empty nodes

      // Set invariances
      if (n == n.mirror(true, false, false)) n.set_axis_invariant(0);
      if (n == n.mirror(false, true, false)) n.set_axis_invariant(1);
      if (n == n.mirror(false, false, true)) n.set_axis_invariant(2);

      bool cx, cy, cz;
      octree_node_t nC = n.get_canonical(cx, cy, cz);

      // Check children invariances
      if (lev < (m_octree.m_levels - 1)) 
        invert_invs(nC, lev, cx, cy, cz);

      if (unique_nodes_checker.find(nC) != unique_nodes_checker.end()) 
      {
        correspondences[i] = mirrored_node_t(cx, cy, cz, unique_nodes_checker[nC]);
      } 
      else 
      { 
        // !found
        unique_nodes_checker[nC] = (Word)unique_nodes.size();
        correspondences[i] = mirrored_node_t(cx, cy, cz, Word(unique_nodes.size()));
        unique_nodes.push_back(nC);
      }
    }
    m_octree.m_data[lev].clear();
    m_octree.m_data[lev] = unique_nodes;
    m_octree.m_data[lev].shrink_to_fit();
    m_octree.m_node_count += m_octree.m_data[lev].size();

    for (Word i = 0; i < m_octree.m_data[lev - 1].size(); i++) 
    {
      octree_node_t &n = m_octree.m_data[lev - 1][i];
      for (id_t j = 0; j < 8; j++) 
      {
        if (n.has_child_ptr(j)) 
        {
          mirrored_node_t mn = correspondences[n.children[j]];
          n.children[j] = mn.id;
          if (mn.mirror_x) n.set_child_mirrored(0, j);
          if (mn.mirror_y) n.set_child_mirrored(1, j);
          if (mn.mirror_z) n.set_child_mirrored(2, j);
        }
      }
    }
  }

  //m_stats.to_sdag_time = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - m_clock);
  //m_stats.sdag_node_count = m_n_nodes;
  m_state = STATE_SDAG;

  //printf("OK! [%s]\n", std::chrono::duration_cast<std::chrono::microseconds>(m_stats.to_sdag_time).count());
}

*/
bool octree_exporter::to_obj(const octree& tree, const std::string& path)
{
  // TODO implement
  return true;
}






bool octree_exporter::to_vox(const octree& tree, const std::string& path)
{
  struct voxel_yuv_t
  {
    std::array<float, 3> position;
    std::array<float, 3> yuv;
  };
  std::vector<voxel_yuv_t> world_voxels;

  struct stack_item_t 
  {
    uint32_t level;
    uint32_t index;
    float center[3];
    float yuv[3];
  };

  float root_center[3] = {
    0.5f * (tree.m_bbox.min[0] + tree.m_bbox.max[0]),
    0.5f * (tree.m_bbox.min[1] + tree.m_bbox.max[1]),
    0.5f * (tree.m_bbox.min[2] + tree.m_bbox.max[2])
  };

  std::queue<stack_item_t> queue_stack;
  queue_stack.push({0, 0, {root_center[0], root_center[1], root_center[2]}, {0.0f, 0.0f, 0.0f}}); // Root Node

  float children_centers[8][3];

  while (!queue_stack.empty())
  {
    stack_item_t qi = queue_stack.front(); queue_stack.pop();

    const octree_node_t& node = tree.m_data[qi.level][qi.index];

    float k = float(tree.m_root_side) / float(1U << (qi.level + 2));

    for (int c = 0; c < 8; ++c)
    {
      children_centers[c][0] = qi.center[0] + ((c & 1) ? +k : -k);
      children_centers[c][1] = qi.center[1] + ((c & 2) ? +k : -k);
      children_centers[c][2] = qi.center[2] + ((c & 4) ? +k : -k);
    }

    for (int i = 7; i >= 0; --i)
    {
      if (node.has_child_ptr(i) && (qi.level < (tree.m_levels - 1)))
      {
        float r, g, b;
        r = node.yuv[0] + qi.yuv[0];
        g = node.yuv[1] + qi.yuv[1];
        b = node.yuv[2] + qi.yuv[2];
        
        stack_item_t new_item;
        new_item.index = node.children[i];
        new_item.level = qi.level + 1;
        new_item.center[0] = children_centers[i][0];
        new_item.center[1] = children_centers[i][1];
        new_item.center[2] = children_centers[i][2];
        new_item.yuv[0] = r;
        new_item.yuv[1] = g;
        new_item.yuv[2] = b;
        queue_stack.push(new_item);
      } // LEAF - Only store final level
      else if (!node.has_child_ptr(i) && (qi.level >= (tree.m_levels - 1)))
      {        
        std::array<float, 3> yuv;
        yuv[0] = (int)qi.yuv[0]; // CYCbCr2R(y, cr, cb);
        yuv[1] = (int)qi.yuv[1]; // CYCbCr2G(y, cr, cb);
        yuv[2] = (int)qi.yuv[2]; // CYCbCr2B(y, cr, cb);
        voxel_yuv_t voxel;
        voxel.yuv[0] = yuv[0];
        voxel.yuv[1] = yuv[1];
        voxel.yuv[2] = yuv[2];
        voxel.position[0] = children_centers[i][0];
        voxel.position[1] = children_centers[i][1];
        voxel.position[2] = children_centers[i][2];
        world_voxels.push_back(voxel);
      }
    }
  }

  // Converts 
  { 
    const float COLOR_THRESHOLD = 20.0f; 
    float bbox_min[3], bbox_max[3];
    bbox_min[0] =  DBL_MAX;
    bbox_min[1] =  DBL_MAX;
    bbox_min[2] =  DBL_MAX;

    bbox_max[0] = -DBL_MAX;
    bbox_max[1] = -DBL_MAX;
    bbox_max[2] = -DBL_MAX;

    // Compute bounding box
    for (const auto& p : world_voxels) 
    {
      bbox_min[0] = std::min(bbox_min[0], p.position[0]);
      bbox_min[1] = std::min(bbox_min[1], p.position[1]);
      bbox_min[2] = std::min(bbox_min[2], p.position[2]);

      bbox_max[0] = std::max(bbox_max[0], p.position[0]);
      bbox_max[1] = std::max(bbox_max[1], p.position[1]);
      bbox_max[2] = std::max(bbox_max[2], p.position[2]);
    }

    float extent[3] = {
      bbox_max[0] - bbox_min[0],
      bbox_max[1] - bbox_min[1],
      bbox_max[2] - bbox_min[2]
    };

    int output_resolution = std::min(1 << tree.m_levels, 256);
    float scale = static_cast<float>(output_resolution - 1) / std::max({extent[0], extent[1], extent[2]});

    float offset[3] = { bbox_min[0], bbox_min[1], bbox_min[2] };

    int dimensions[3] = {0, 0, 0};
    std::vector<voxel_t> voxels;

    // Palette index 0 reserved for transparency, so start palette with empty
    std::vector<std::array<uint8_t, 3>> clustered_palette;
    std::vector<uint32_t> palette;  // final RGBA palette values

    std::map<uint32_t, int> cluster_map; // quick lookup by exact quantized color

    for (const auto& v : world_voxels)
    {
      float norm[3] = {
        (v.position[0] - offset[0]) * scale,
        (v.position[1] - offset[1]) * scale,
        (v.position[2] - offset[2]) * scale
      };

      int grid[3];
      for (int i = 0; i < 3; ++i) 
      {
        int rounded = static_cast<int>(norm[i] + (norm[i] < 0.0f ? -0.5f : 0.5f));
        grid[i] = std::clamp(rounded, 0, 255);
      }

      // Convert YUV to RGB
      int yf = static_cast<int>(v.yuv[0]);
      int uf = static_cast<int>(v.yuv[1]);
      int vf = static_cast<int>(v.yuv[2]);
      uint8_t rgb[3];
      //rgb[0] = CYCbCr2R(yf, uf, vf);
      //rgb[1] = CYCbCr2G(yf, uf, vf);
      //rgb[2] = CYCbCr2B(yf, uf, vf);

      // Pack RGB to quantized key for quick map lookup
      uint32_t color_key = (static_cast<uint32_t>(rgb[0]) << 16) |
                           (static_cast<uint32_t>(rgb[1]) << 8)  |
                           (static_cast<uint32_t>(rgb[2]));

      int palette_index = 2;

      auto it = cluster_map.find(color_key);
      if (it != cluster_map.end()) {
        // Exact quantized color found, reuse index
        palette_index = it->second;
      } else {
        // No exact match, search clustered_palette for close colors
        int best_match = -1;
        float best_dist_sq = COLOR_THRESHOLD * COLOR_THRESHOLD;

        for (size_t i = 0; i < clustered_palette.size(); ++i) {
          float dr = float(rgb[0]) - clustered_palette[i][0];
          float dg = float(rgb[1]) - clustered_palette[i][1];
          float db = float(rgb[2]) - clustered_palette[i][2];
          float dist_sq = dr*dr + dg*dg + db*db;

          if (dist_sq < best_dist_sq) {
            best_dist_sq = dist_sq;
            best_match = static_cast<int>(i + 1); // +1 for palette index offset (0 reserved)
          }
        }

        if (best_match != -1) {
          palette_index = best_match;
          // Cache exact color key to that palette index for speed
          cluster_map[color_key] = palette_index;
      } else {
        // No close match, add new color if room
        if (clustered_palette.size() < 255) {
          clustered_palette.push_back({ rgb[0], rgb[1], rgb[2] });
          uint32_t rgba = (255u << 24) | (rgb[2] << 16) | (rgb[1] << 8) | rgb[0];
          palette.push_back(rgba);

          palette_index = static_cast<int>(palette.size()) - 1; // new index (1-based)
          cluster_map[color_key] = palette_index;
        } else {
          // Palette full, fallback to closest found or index 1
          palette_index = (best_match != -1) ? best_match : 2;
        }
      }
    }

    voxels.push_back({
      static_cast<uint8_t>(grid[0]),
      static_cast<uint8_t>(grid[1]),
      static_cast<uint8_t>(grid[2]),
      static_cast<uint8_t>(palette_index)
    });

    for (int i = 0; i < 3; ++i)
      dimensions[i] = std::max(dimensions[i], grid[i] + 1);
  }

  // Build vox_palette 256 colors with transparent index 0
  std::vector<uint32_t> vox_palette(256, 0);
  for (size_t i = 0; i < palette.size(); ++i) {
    vox_palette[i] = palette[i];
  }

  write_vox_file("new_output.vox",
                 voxels,
                 dimensions[0], dimensions[1], dimensions[2],
                 vox_palette);
  }
  return true;

#ifdef AAAA 

  uint32_t n_visited_nodes = 0;
struct queue_item_t 
  {
    Word node_id;
    uint8_t level;
    float center[3];
    float parent_yuv[3]; // Propagated YUV from parent
  };

  std::queue<queue_item_t> queue;

  float root_center[3] = {
    0.5f * (tree.m_bbox.min[0] + tree.m_bbox.max[0]),
    0.5f * (tree.m_bbox.min[1] + tree.m_bbox.max[1]),
    0.5f * (tree.m_bbox.min[2] + tree.m_bbox.max[2])
  };

  float root_yuv[3] = {0.0f, 0.0f, 0.0f};

  queue.push({0, 0, {root_center[0], root_center[1], root_center[2]}, {0.0f, 0.0f, 0.0f}});

  const uint32_t levels = tree.m_levels;

  struct voxel_yuv_t 
  {
    std::array<float, 3> position;
    std::array<float, 3> yuv;
  };

  std::vector<voxel_yuv_t> world_voxels;

{
std::vector<std::array<float, 3>> tree_colors;


  // we create a stack.
  struct stack_item_t {
    uint32_t level;
    uint32_t index;
    float center[3];
    float yuv[3];
  };

  std::queue<stack_item_t> queue_stack;
  queue_stack.push({0, 0,  {root_center[0], root_center[1], root_center[2]},{0.0f, 0.0f, 0.0f}}); // Root Node

  while (!queue_stack.empty())
  {
    stack_item_t qi = queue_stack.front(); queue_stack.pop();

    const octree_node_t& node = tree.m_data[qi.level][qi.index];

    float k = float(tree.m_root_side) / float(1U << (qi.level + 2));

    for (int i = 7; i >= 0; --i)
    {
      float child_center[3] = {
        qi.center[0] + ((i & 1) ? +k : -k),
        qi.center[1] + ((i & 2) ? +k : -k),
        qi.center[2] + ((i & 4) ? +k : -k)
      };

      if (node.has_child_ptr(i) &&  (qi.level + 1) < tree.m_levels)
      {
        float r, g, b;
        r = node.yuv[0] + qi.yuv[0];
        g = node.yuv[1] + qi.yuv[1];
        b = node.yuv[2] + qi.yuv[2];
        
        stack_item_t new_item;
        new_item.index = node.children[i];
        new_item.level = qi.level + 1;
        new_item.center[0] = child_center[0];
        new_item.center[1] = child_center[1];
        new_item.center[2] = child_center[2];
        new_item.yuv[0] = r;
        new_item.yuv[1] = g;
        new_item.yuv[2] = b;
        queue_stack.push(new_item);
      } 
      else if (!node.has_child_ptr(i)) // LEAF
      {        
        std::array<float, 3> yuv;
        yuv[0] = (int)qi.yuv[0]; // CYCbCr2R(y, cr, cb);
        yuv[1] = (int)qi.yuv[1]; // CYCbCr2G(y, cr, cb);
        yuv[2] = (int)qi.yuv[2]; // CYCbCr2B(y, cr, cb);
        voxel_yuv_t voxel;
        voxel.yuv[0] = yuv[0];
        voxel.yuv[1] = yuv[1];
        voxel.yuv[2] = yuv[2];
        voxel.position[0] = child_center[0];
        voxel.position[1] = child_center[1];
        voxel.position[2] = child_center[2];
        world_voxels.push_back(voxel);
        tree_colors.push_back(yuv);
      }
    }
  }
  
#ifdef AAA 
  // Root level YUVs are already absolute; propagate down
  for (int lev = 1; lev < tree.m_levels; ++lev)
  {
    for (const auto& parent : tree.m_data[lev - 1])
    {
      for (int i = 0; i < 8; ++i)
      {
        if (parent.has_child(i))
        {
          const auto& n = tree.m_data[lev][parent.children[i]];

          int y = n.yuv[0], cr = n.yuv[1], cb = n.yuv[2];
          float r, g, b;
          r = (int) n.yuv[0] + 128; // CYCbCr2R(y, cr, cb);
          g = (int) n.yuv[1] + 128; // CYCbCr2G(y, cr, cb);
          b = (int) n.yuv[2] + 128; // CYCbCr2B(y, cr, cb);
          
          // collect all yuv values up
          for (int level = lev; level < tree.m_levels; ++level)
          {
            const auto& child = tree.m_data[level][parent.children[i]];

            r += (int) child.yuv[0]; // CYCbCr2R(y, cr, cb);
            g += (int) child.yuv[1]; // CYCbCr2G(y, cr, cb);
            b += (int) child.yuv[2]; // CYCbCr2B(y, cr, cb);
          }

          tree_colors.push_back({r,g,b});
        }
      }
    }
  }

#endif 
  std::vector<uint8_t> palette;
palette.reserve(tree_colors.size() * 3);  // reserve based on actual input

for (const auto& yuv : tree_colors)
{
    int yf = static_cast<int>(yuv[0]);
    int uf = static_cast<int>(yuv[1]);
    int vf = static_cast<int>(yuv[2]);

    int r = CYCbCr2R(yf, uf, vf);
    int g = CYCbCr2G(yf, uf, vf);
    int b = CYCbCr2B(yf, uf, vf);

    palette.push_back(static_cast<uint8_t>(r));
    palette.push_back(static_cast<uint8_t>(g));
    palette.push_back(static_cast<uint8_t>(b));
}

size_t color_count = palette.size() / 3;

// Round up to the nearest square size
int w = static_cast<int>(std::ceil(std::sqrt(color_count)));
int h = static_cast<int>(std::ceil(static_cast<float>(color_count) / w));
std::vector<uint8_t> image(w * h * 3, 0);  // default black padding

for (size_t i = 0; i < color_count; ++i)
{
    image[i * 3 + 0] = palette[i * 3 + 0];
    image[i * 3 + 1] = palette[i * 3 + 1];
    image[i * 3 + 2] = palette[i * 3 + 2];
}

  stbi_write_png("palette.png", w, h, 3, image.data(), w * 3);
}
  // What we need to do is keep appending the previous YUV




  #ifdef OLD
  while (!queue.empty()) 
  {
    queue_item_t qi = queue.front(); queue.pop();
    const auto& node = tree.m_data[qi.level][qi.node_id];

    // Reconstruct this node’s YUV by adding residual to parent YUV
    float node_yuv[3] = {
      qi.parent_yuv[0] + node.yuv[0],
      qi.parent_yuv[1] + node.yuv[1],
      qi.parent_yuv[2] + node.yuv[2]
    };

    // Size offset for next level
    float k = float(tree.m_root_side) / float(1U << (qi.level + 2));

    for (int i = 0; i < 8; ++i)
    {
      if (!node.has_child(i)) {
        continue;
      }

      float child_center[3] = {
        qi.center[0] + ((i & 1) ? +k : -k),
        qi.center[1] + ((i & 2) ? +k : -k),
        qi.center[2] + ((i & 4) ? +k : -k)
      };

      const bool is_leaf = (qi.level == levels) || !node.has_child_ptr(i);

      if (is_leaf) 
      {
        // Store Propagated YUV
        world_voxels.push_back({
          {child_center[0], child_center[1], child_center[2]},
          // {node.yuv[0] + 128, node.yuv[1] + 128, node.yuv[2] + 128}
          {node_yuv[0], node_yuv[1], node_yuv[2]} // already reconstructed
        });
      } 
      else 
      {
        queue.push({
          node.children[i],
          static_cast<uint8_t>(qi.level + 1),
          {child_center[0], child_center[1], child_center[2]},
          {node_yuv[0], node_yuv[1], node_yuv[2]} // pass down reconstructed YUV
        });
      }
    }

    #ifdef AAA 

    queue_item_t qi = queue.front(); queue.pop();
    const auto& node = tree.m_data[qi.level][qi.node_id];

    // Reconstruct this node’s YUV by adding residual to parent YUV
    float node_yuv[3] = {
      node.yuv[0],
      node.yuv[1],
      node.yuv[2]
    };

    // Size offset for next level
    float k = float(tree.m_root_side) / float(1U << (qi.level + 2));

    for (int i = 0; i < 8; ++i)
    {
      if (!node.has_child(i)) continue;

      float child_center[3] = {
        qi.center[0] + ((i & 1) ? +k : -k),
        qi.center[1] + ((i & 2) ? +k : -k),
        qi.center[2] + ((i & 4) ? +k : -k)
      };

      const bool is_leaf = (qi.level + 1 == levels) || !node.has_child_ptr(i);

      if (is_leaf) 
      {
        world_voxels.push_back({
          {child_center[0], child_center[1], child_center[2]},
          {node_yuv[0], node_yuv[1], node_yuv[2]} // already reconstructed
        });
      } 
      else 
      {
        queue.push({
          node.children[i],
          static_cast<uint8_t>(qi.level + 1),
          {child_center[0], child_center[1], child_center[2]},
          {qi.parent_yuv[0] + node_yuv[0], qi.parent_yuv[1] + node_yuv[1], qi.parent_yuv[2] + node_yuv[2]} // pass down reconstructed YUV
        });
      }
    }
  
    continue;


    n_visited_nodes++;

    if (qi.level > levels) 
      continue;

    const auto& level_nodes = tree.m_data[qi.level];
    if (qi.node_id >= level_nodes.size()) 
      continue;

    const auto& n = level_nodes[qi.node_id];
    if (!n.has_children()) continue;

    double k = root_side / std::pow(2.0, qi.level + 1); // half-size of child

    for (int i = 0; i < 8; ++i) 
    {
      if (!n.has_child(i)) continue;


      
      float child_center[3];
      //child_center[0] = qi.center[0] + static_cast<float>(k * k_offsets[i][0]);
      //child_center[1] = qi.center[1] + static_cast<float>(k * k_offsets[i][1]);
      //child_center[2] = qi.center[2] + static_cast<float>(k * k_offsets[i][2]);
      
      // Convert [0,1] YUV to centered float (-0.5 to +0.5), then accumulate
      float local_yuv[3];
      local_yuv[0] = 0.0f;
      local_yuv[1] = 0.0f;
      local_yuv[2] = 0.0f;

      if (qi.level == levels - 1) 
      {
        local_yuv[0] = n.yuv[0];
        local_yuv[1] = n.yuv[1];
        local_yuv[2] = n.yuv[2];
      }
      else 
      {
        local_yuv[0] = n.yuv[0] - 0.5f;
        local_yuv[1] = n.yuv[1] - 0.5f;
        local_yuv[2] = n.yuv[2] - 0.5f;
      }

      float current_yuv[3];
      current_yuv[0] = qi.parent_yuv[0] + local_yuv[0];
      current_yuv[1] = qi.parent_yuv[1] + local_yuv[1];
      current_yuv[2] = qi.parent_yuv[2] + local_yuv[2];

      // If we're at a leaf node, store the final position and YUV
      if (qi.level == levels - 1) 
      {
        voxel_yuv_t voxel;
        voxel.position[0] = child_center[0];
        voxel.position[1] = child_center[1];
        voxel.position[2] = child_center[2];
        voxel.yuv[0]      = current_yuv[0];
        voxel.yuv[1]      = current_yuv[1];
        voxel.yuv[2]      = current_yuv[2];
        world_voxels.push_back(voxel);
      }

      // Continue traversal
      if ((qi.level + 1) < levels && n.has_child_ptr(i)) 
      {
        queue_item_t new_item;
        new_item.node_id   = n.children[i];
        new_item.level     = qi.level + 1;
        new_item.center[0] = child_center[0];
        new_item.center[1] = child_center[1];
        new_item.center[2] = child_center[2];
        new_item.parent_yuv[0] = current_yuv[0];
        new_item.parent_yuv[1] = current_yuv[1];
        new_item.parent_yuv[2] = current_yuv[2];
        queue.push(new_item);
      }
    }
    #endif 
  }
#endif 
  // Debug info
  for (uint32_t i = 0; i < levels; ++i)
    printf("Level %u: %zu nodes\n", i, tree.m_data[i].size());

  printf("Visited %u nodes\n", n_visited_nodes);
  printf("Extracted %zu voxel centers\n", world_voxels.size());


  // Compute bounding box of voxel data
  float bbox_min[3], bbox_max[3];
  bbox_min[0] =  DBL_MAX;
  bbox_min[1] =  DBL_MAX;
  bbox_min[2] =  DBL_MAX;

  bbox_max[0] = -DBL_MAX;
  bbox_max[1] = -DBL_MAX;
  bbox_max[2] = -DBL_MAX;

  for (const auto& p : world_voxels) 
  {
    bbox_min[0] = std::min(bbox_min[0], p.position[0]);
    bbox_min[1] = std::min(bbox_min[1], p.position[1]);
    bbox_min[2] = std::min(bbox_min[2], p.position[2]);

    bbox_max[0] = std::max(bbox_max[0], p.position[0]);
    bbox_max[1] = std::max(bbox_max[1], p.position[1]);
    bbox_max[2] = std::max(bbox_max[2], p.position[2]);
  }

  float extent[3];
  extent[0] = bbox_max[0] - bbox_min[0];
  extent[1] = bbox_max[1] - bbox_min[1];
  extent[2] = bbox_max[2] - bbox_min[2];
  double max_extent = std::max({extent[0], extent[1], extent[2]});

  // Scale factor to fit in 255³ space
  
  // Logical resolution based on octree depth
int logical_resolution = 1 << tree.m_levels; // e.g. 8 levels = 256³

int output_resolution = std::min(logical_resolution, 256);
double scale = static_cast<double>(output_resolution - 1) / max_extent;

  //double scale = 255.0 / max_extent;


  float offset[3];
  offset[0] = bbox_min[0];
  offset[1] = bbox_min[1];
  offset[2] = bbox_min[2];

  std::vector<voxel_t> voxels;
  int dimensions[3];
  dimensions[0] = 0;
  dimensions[1] = 0;
  dimensions[2] = 0;

  std::map<uint32_t, uint8_t> color_to_index;
  std::vector<uint32_t> palette(256, 0); // index 0 is reserved (transparent)
  uint8_t next_index = 1;

  for (const auto& v : world_voxels) 
  {
    float norm[3];
    norm[0] = (v.position[0] - offset[0]) * scale;
    norm[1] = (v.position[1] - offset[1]) * scale;
    norm[2] = (v.position[2] - offset[2]) * scale;

    int grid[3];
    for (int i = 0; i < 3; ++i) 
    {
      // Round to nearest integer
      int rounded = static_cast<int>(norm[i] + 0.5f); // handles positive values
      if (norm[i] < 0.0f) rounded = static_cast<int>(norm[i] - 0.5f); // handles negative values

      // Clamp to [0, 255]
      if (rounded < 0) rounded = 0;
      if (rounded > 255) rounded = 255;

      grid[i] = rounded;
    }

    // Color
    int yf = static_cast<int>(v.yuv[0]);
    int uf = static_cast<int>(v.yuv[1]);
    int vf = static_cast<int>(v.yuv[2]);

    int r = CYCbCr2R(yf, uf, vf); // todo: flip cr & cb?
    int g = CYCbCr2G(yf, uf, vf);
    int b = CYCbCr2B(yf, uf, vf);
    /*
    float yf, uf, vf;
    float rf, gf, bf;
    uint8_t r, g, b;

    yf = float(v.yuv[0]);
    uf = float(v.yuv[1]) - 128.0f;
    vf = float(v.yuv[2]) - 128.0f;

    rf = yf + 1.13983f * vf;
    gf = yf - 0.39465f * uf - 0.58060f * vf;
    bf = yf + 2.03211f * uf;

    r = static_cast<uint8_t>(std::clamp(int(rf + 0.5f), 0, 255));
    g = static_cast<uint8_t>(std::clamp(int(gf + 0.5f), 0, 255));
    b = static_cast<uint8_t>(std::clamp(int(bf + 0.5f), 0, 255));
*/
    uint32_t rgba = (255 << 24) | (b << 16) | (g << 8) | r;

    uint8_t color_index = 0;
    auto it = color_to_index.find(rgba);
    if (it != color_to_index.end()) 
    {
      color_index = it->second;
    } 
    else 
    {
        if (next_index >= 256) {
          spdlog::info("reached overflow");
          color_index = 0; // fallback to avoid overflow
        }
        else 
        {
          color_index = next_index++;
          palette[color_index] = rgba;
          color_to_index[rgba] = color_index;
        }
    }

    voxels.push_back({
      static_cast<uint8_t>(grid[0]),
      static_cast<uint8_t>(grid[1]),
      static_cast<uint8_t>(grid[2]),
      color_index
    });

    dimensions[0] = std::max(dimensions[0], grid[0] + 1);
    dimensions[1] = std::max(dimensions[1], grid[1] + 1);
    dimensions[2] = std::max(dimensions[2], grid[2] + 1);

  }

  // Convert max index to size
 // dimensions[0] += 1;
 // dimensions[1] += 1;
 // dimensions[2] += 1;

  write_vox_file("new_output.vox", voxels, 
                 dimensions[0], dimensions[1], dimensions[2], 
                 palette);
  
                 /*
  size_t palette_size = unique_colors.size();
  if (palette_size == 0) return true;

  std::vector<uint8_t> image_data(palette_size * 3);
  size_t idx = 0;
  for (auto& colors : unique_colors)
  {
    image_data[idx++] = colors[0];
    image_data[idx++] = colors[1];
    image_data[idx++] = colors[2];
  }

    spdlog::info("writing palette PNG");
    stbi_write_png("palette.png", palette_size, 1, 3, image_data.data(), palette_size * 3);
*/
  return true;
  #endif 
}

void octree_exporter::write_vox_chunk(std::ofstream& out, const std::string& chunk_id, const std::vector<uint8_t>& data)
{
  out.write(chunk_id.c_str(), 4);

  uint32_t size = static_cast<uint32_t>(data.size());
  uint32_t children = 0;

  out.write(reinterpret_cast<const char*>(&size), 4);
  out.write(reinterpret_cast<const char*>(&children), 4);

  out.write(reinterpret_cast<const char*>(data.data()), size);
}




/** Computes a uint64_t hash based on the child bitmasks of a node's children **/
std::hash<uint64_t> hash64;
uint64_t octree_builder::compute_node_hash(const octree_node_t& node, unsigned int depth, std::vector<uint64_t>& childHashes)
{
  uint64_t key = 0;

  // At depth 0, just return the child mask
  if (depth == 0) 
  {
    key += node.children_bitmask;
    return key;
  }
  // At depth 1, concat all 8-bit child masks into a 64 bit int
  else if (depth == 1) 
  {
    for (unsigned int c = 0; c < 8; ++c) 
    {
      // shift the bit mask of children into the key
      key = key << 8u;
      if (node.has_child_ptr(c)) 
      {
        key += m_octree.m_data[node.children_levels[c]][node.children[c]].children_bitmask;
      }
    }
  }
  // For higher depths, combine all children keys with XOR
  else 
  {
    for (unsigned int c = 0; c < 8; ++c) {
      uint64_t origKeyHash = hash64(key);
      uint64_t childHash = origKeyHash << (c + 1u); // add some pseudo randomness when no child is at index c

      if (node.has_child_ptr(c)) {
        const auto& child = m_octree.m_data[node.children_levels[c]][node.children[c]];
        // reuse previous hash if available
        if (childHashes.empty()) {
          childHash = hash64(compute_node_hash(child, depth - 1, childHashes));
        } else {
          childHash = hash64(childHashes[node.children[c]]); // todo: hash64 of this or not?
        }
      }

      // bit shift so that identical child hashes don't cancel each other out
      key = (origKeyHash << 1u) ^ childHash; // xor of hash of current key and child key
      key = key ^ origKeyHash; // Hash with original key to make the hash truly asymmetrical
    }
  }
  return key;
};


#define WRITE_KEYS_TO_FILE 0
/** Builds a multi-map of NodeHash -> Nodes with same hash */
void octree_builder::build_multimap(
    unsigned int depth,
    std::vector<std::multimap<uint64_t, Word>>& matchMaps,
    std::vector<std::vector<uint64_t>>& hashes,
    unsigned int levStart,
    unsigned int levEnd)
{
    printf("[Hashing @D%u...", depth);
    fflush(stdout);

#if WRITE_KEYS_TO_FILE
    std::ofstream myfile("keys-" + std::to_string(depth) + ".txt", std::ios::out | std::ios::trunc);
#endif
    for (int lev = levEnd - 1; lev >= levStart; --lev) {
      // If hashes have already been computed, hash computation can be skipped
      // Note: Should be cleared beforehand if you do not want this
      if (!hashes[lev].empty()) {
        continue;
      }

      hashes[lev].resize(m_octree.m_data[lev].size());
      matchMaps[lev].clear();

      for (Word nodeIndex = 0; nodeIndex < m_octree.m_data[lev].size(); ++nodeIndex) {
        uint64_t key = compute_node_hash(m_octree.m_data[lev][nodeIndex],
                                         depth,
                                         hashes[std::min(m_octree.m_levels - 1u, lev + 1u)]);
        
        matchMaps[lev].insert(std::make_pair(key, nodeIndex));
        hashes[lev][nodeIndex] = key;
#if WRITE_KEYS_TO_FILE
        myfile << std::to_string(lev) + ", " + std::to_string(_data[lev][nodeIndex].childrenBitmask) + " ->\t " + std::to_string(key) + "\n";
        stdout
#endif
    }
  }
#if WRITE_KEYS_TO_FILE
  myfile.close();
#endif
  printf("]");
  fflush(stdout);
};





/** Sorts nodes so that the node with the most refences is at index 0. Also updates pointers accordingly */
std::vector<std::vector<Word>> octree_builder::sort_by_effective_ref_count()
{
  printf("Sorting nodes based on effective ref count: Level ");
  fflush(stdout);
  std::vector<std::vector<unsigned int>> refCounts(m_octree.m_levels);
  refCounts[0].emplace_back(1);

  // Pre-count effective ref counts
  for (int lev = 1; lev < m_octree.m_levels; ++lev) {
    refCounts[lev].assign(m_octree.m_data[lev].size(), 0);

    // count num of references in the superior level
    for (Word nodeIndex = 0; nodeIndex < m_octree.m_data[lev - 1].size(); ++nodeIndex) 
    {
      const octree_node_t& n = m_octree.m_data[lev - 1][nodeIndex];
      // Add the ref counts from the parent to each child. -> If same child is referenced multiple times, add multiple times
      for (int c = 0; c < 8; ++c)
        if (n.has_child_ptr(c))
          refCounts[lev][n.children[c]] += refCounts[lev - 1][nodeIndex];
    }
  }

  /** Stolen from encoded_ssvdag.cpp */
  // histogram vector with pairs of idx, number of pointers to the nodes
  std::vector<std::pair<Word, unsigned int>> hist;

  // indirection vector to map between one level indices (position in the vector) and their children offsets
  std::vector<Word> indirection;

  // Sort
  for (int lev = m_octree.m_levels - 1; lev >= 0; --lev) {
    printf(" %u..", lev);
    fflush(stdout);

    hist.resize(m_octree.m_data[lev].size());
    hist.shrink_to_fit();

    // refs initialization to ordered indices and zeros
    for (Word i = 0; i < m_octree.m_data[lev].size(); ++i) {
      hist[i].first = i; // idx
      hist[i].second = refCounts[lev][i]; // num of refs
    }

    if (lev > 0) { // Don't do it for the root node
      // sort by number of references (c++11's lambdas r00lez) ;D
      std::sort(hist.begin(), hist.end(),
        [](std::pair<Word, Word> a, std::pair<Word, Word> b) { return a.second > b.second; });
    }

    std::vector<Word> newIndirection(m_octree.m_data[lev].size());
    std::vector<octree_node_t> sortedNodes(m_octree.m_data[lev].size());

    for (Word i = 0; i < hist.size(); ++i) {
      if (lev != m_octree.m_levels - 1) {
        octree_node_t& n = m_octree.m_data[lev][hist[i].first];
        for (int c = 7; c >= 0; --c) {
          if (n.has_child(c)) {
            n.children[c] = indirection[n.children[c]];
          }
        }
      }

      newIndirection[hist[i].first] = i;
      sortedNodes[i] = m_octree.m_data[lev][hist[i].first];
      refCounts[lev][i] = hist[i].second;
    }

    indirection = newIndirection;

    m_octree.m_data[lev].clear();
    m_octree.m_data[lev].shrink_to_fit();
    m_octree.m_data[lev] = sortedNodes;
  }
  printf(" Done!\n");

#if 1
  printf("DEBUG: Check how often nodes are referenced [effective ref count]\n");
  unsigned int histSize = 10; // num of ref counts to keep track of

  // csv header
  printf("Level");
  for (unsigned int i = 1; i < histSize; ++i) {
      printf(", %u", i);
  }
  printf(", Total nodes\n");

  for (unsigned int lev = 1; lev < m_octree.m_levels; ++lev) {
      //        printf("- LEVEL %u, total nodes: %zu\n", lev, _data[lev].size());
      std::vector<unsigned int> hist(histSize);
      for (Word nodeIndex = 0; nodeIndex < m_octree.m_data[lev].size(); ++nodeIndex) {
          hist[std::min(refCounts[lev][nodeIndex], (unsigned int)(histSize - 1))] += 1;
      }
      printf("%u", lev);
      for (unsigned int i = 1; i < histSize; ++i) {
          printf(", %u", hist[i]);
      }
      printf(", %zu\n", m_octree.m_data[lev].size());
  }
#endif

  return refCounts;
}











/** Deep recursive subtree difference counter: Counts the difference in leaf nodes between two subtrees **/
void octree_builder::diff_subtrees(
    unsigned int levA,
    unsigned int levB,
    const octree_node_t& nA, // Should be in a lower level than b
    const octree_node_t& nB, // Should be in a higher level than a,
    const unsigned int abortThreshold, // return before full comparison is finished if diff exceeds this number
    unsigned int& accumulator,
    unsigned int& numLeaves)
{
    const int maxDiffPerLeaf = 4;

    // If nA is a leaf node, simply compare their child masks, since it doesn't matter what happens further down in B
    if (levA == m_octree.m_levels - 1) {
        int leafDiff = 0;
        numLeaves++;
        for (int i = 0; i < 8; ++i) {
            if (nA.has_child(i) != nB.has_child(i)) {
                accumulator++;
                leafDiff++;
            }
        }
        if (leafDiff > maxDiffPerLeaf)
            accumulator += abortThreshold + 1;
        return;
    }

    unsigned int childLevA = levA + 1;
    unsigned int childLevB = levB + 1;

    // Else, compare individual children: For every child
    for (int i = 0; i < 8; ++i) {

        // If the child bits don't match, compare...
        if (nA.has_child(i) != nB.has_child(i)) {
            // int diff = nA.existsChild(i) ? getNumVoxels(levA, nA) : getNumVoxels(levB, nB);
            if (levA == m_octree.m_levels - 2) {
                unsigned int leafDiff = 0;
                numLeaves++;
                // If we're at the level above the leaves, simply check how different they are
                for (int j = 0; j < 8; ++j) {
                    if (nA.has_child(i)
                            ? m_octree.m_data[levA + 1][nA.children[i]].has_child(j)
                            : m_octree.m_data[levB + 1][nB.children[i]].has_child(j)) {
                        accumulator++;
                        leafDiff++;
                    }
                }

                if (leafDiff > maxDiffPerLeaf) {
                    accumulator += abortThreshold + 1;
                    return;
                }
                continue;
            } else {
                // If it's at a higher level, abort
                // Todo: Could still be a match in some weird edge cases, e.g. if a parent contains 1 child which contains 1 voxel
                // Proper solution: We need to find the amount of voxels in the one subtree that does exist
                accumulator += abortThreshold;
                // Todo: accumulator += getNumVoxels(nA/nB);
                return;
            }
        } else if (!nA.has_child(i) && !nB.has_child(i)) {
            // if they both have no children, continue looking through other children
            continue;
        }

        // Else, both nodes have children at this index: -> compare their subtrees
        const octree_node_t& cA = m_octree.m_data[childLevA][nA.children[i]];
        const octree_node_t& cB = m_octree.m_data[childLevB][nB.children[i]];

        this->diff_subtrees(childLevA, childLevB, cA, cB, abortThreshold, accumulator, numLeaves);
        if (accumulator >= abortThreshold) {
            return;
        }
    }
}







#include "oasis/octree_cluster.hpp"






void octree_builder::to_lossy_dag(float lossyInflation, float allowedLossyDiffFactor, int includedNodeRefCount)
{
  if (m_octree.m_state == STATE_DAG) {
        printf("* Transforming DAG -> Lossy DAG3 ... \n");
    } else {
        printf("ERROR! This is not a DAG!\n");
        return;
    }

    auto refCounts = this->sort_by_effective_ref_count();
    // auto refCounts = this->sortByRefCount();

    m_octree.m_node_count = 1;
    /** Every index denotes the index of the first duplicate of that node in uniqueNodes. Reset for each level. */
    std::vector<Word> correspondences;
    std::vector<octree_node_t> uniqueNodes;
    std::vector<std::multimap<uint64_t, Word>> matchMaps(m_octree.m_levels);
    std::vector<std::vector<uint64_t>> hashes(m_octree.m_levels);
    std::map<Word, bool> uniqueNodesChecker;
    std::map<Word, bool> prevClusterReps, curClusterReps;

    // A map that contains for every node for the level below the current level, which nodes it is similar to and the difference between them
    std::multimap<Word, std::pair<Word, unsigned int>> prevSimilarNodes, curSimilarNodes;

    //sl::time_point ts = sl::real_time_clock::now();

    // For every level, starting at two levels above the leaves...
    for (unsigned int lev = m_octree.m_levels - 2; lev > 0; --lev) {
      //_clock.restart();
      //sl::time_duration timeStamp = _clock.elapsed();
      int stepLogger = (int)round(m_octree.m_data[lev].size() / 10.0f);

      std::vector<cluster::edge_t> edges;

      const unsigned int maxAllowedDiff = std::round(std::pow(m_octree.m_levels - lev, 2) * allowedLossyDiffFactor);
      printf("\tMax voxels: %u. Abort at %u voxels\n", (unsigned int)std::pow(8, m_octree.m_levels - lev), maxAllowedDiff + 1u);

      unsigned int numMatchesTotal = 0;
      unsigned int numLeavesTotal = 0;
      unsigned int diffTotal = 0;

      // Clear the lists used to keep track of correspondences etc
      size_t oldLevSize = m_octree.m_data[lev].size();
      uniqueNodes.clear();
      uniqueNodes.shrink_to_fit();
      correspondences.clear();
      correspondences.resize(oldLevSize, (Word)-1);
      uniqueNodesChecker.clear();

      printf("Level %u: ", lev);
      fflush(stdout);

      //auto tHashStart = _clock.now();
      // Compute node hashes for this node and its children up to the level above the leaves
      unsigned int currentMatchDepth = std::max(m_octree.m_levels - lev - 2, 1u);
      if (lev == m_octree.m_levels - 3) {
        // Since a depth of 1 is used at _levels - 2, those cannot be reused for hashes of _levels - 3
        // So, clear hashes and recompute hashes for level below
        // FIXME: This is an ugly hack
        hashes[m_octree.m_levels - 3].clear();
        build_multimap(0, matchMaps, hashes, lev - 1, lev + 1);
      }
      // Todo: use higher match depth when lossyDiff is higher than 8
      build_multimap(currentMatchDepth, matchMaps, hashes, lev, lev + 1);
      //_stats.lHashing += _clock.now() - tHashStart;

      // size_t xxx = 0;
      // size_t yyy = 0;
      // for (uint32_t i = 0; i < 256; ++i) {
      //     auto candidates = matchMaps[lev].equal_range(i);
      //     auto numCandidates = std::distance(candidates.first, candidates.second);
      //     xxx += numCandidates * (numCandidates - 1);
      //     yyy += numCandidates;
      // }
      // printf("Num nodes: %zu\n", yyy);
      // printf("Max possible matches: %zu\n", xxx);

      //////// FINDING EDGES FOR CLUSTERING ////////
      // For all nodes in this level, in reverse order (starting with least referenced)
      //printf("\n\tFinding similar nodes [%i threads]... ", (int)omp_get_max_threads());
      fflush(stdout);

      //auto tSimNodeStart = _clock.now();

      //std::vector<bool> isParentOfClusterReps(_data[lev].size());
      //size_t numParentClusters = 0;
      //for (int idA = 0; idA < _data[lev].size(); ++idA) {
      //    const auto& n = _data[lev][idA];
      //    // Don't merge nodes that are a parent of a cluster representative
      //    bool isParentOfClusterRep = false;
      //    for (int c = 0; c < 8; ++c) {
      //        if (n.existsChild(c)) {
      //            if (prevClusterReps.find(n.children[c]) != prevClusterReps.end()) {
      //                isParentOfClusterRep = true;
      //                // curClusterReps[idA] = true; // this node is an indirect parent of a cluster rep
      //            }
      //        }
      //    }
      //    isParentOfClusterReps[idA] = isParentOfClusterRep;
      //    if (isParentOfClusterRep)
      //        ++numParentClusters;
      //}
      //printf("Num parent clusters: %zu / %zu\n", numParentClusters, _data[lev].size());

      // Todo: Try out #pragma omp declare reduction (merge : std::vector<int> : omp_out.insert(omp_out.end(), omp_in.begin(), omp_in.end()))
      // #pragma omp parallel for schedule(dynamic, 2)
      for (int idA = (int)m_octree.m_data[lev].size() - 1; idA >= 0; --idA) {

        if ((idA % stepLogger == 0)) {
          printf("%.0f%%..", round(100.f * (1.0 - (float)idA / (float)m_octree.m_data[lev].size())));
          fflush(stdout);
        }
        // only cluster nodes with 1 ref
        if (refCounts[lev][idA] > includedNodeRefCount)
          continue; // should break but not sure if that affects omp stuff

        const octree_node_t& n = m_octree.m_data[lev][idA];
        //            uint64_t nAKey = computeNodeHash(n, currentMatchDepth);
        // Use pre-computed hash to avoid cascade of lossy error
        uint64_t nAKey = hashes[lev][idA];

        // Don't merge nodes that are a parent of a cluster representative
        bool isParentOfClusterRep = false;
        for (int c = 0; c < 8; ++c) 
        {
          if (!isParentOfClusterRep && n.has_child(c)) 
          {
#pragma omp critical
            if (prevClusterReps.find(n.children[c]) != prevClusterReps.end()) {
              isParentOfClusterRep = true;
              curClusterReps[idA] = true; // this node is an indirect parent of a cluster rep
            }
          }
        }
        if (isParentOfClusterRep)
          continue;

        // if (isParentOfClusterReps[idA])
        //     continue;

        if (lev == m_octree.m_levels - 2) {
          for (int i = 0; i < 64; ++i) {
            uint64_t nAKeyMod = nAKey ^ (uint64_t(1) << i);
            auto candidates = matchMaps[lev].equal_range(nAKeyMod);
            for (auto it = candidates.first; it != candidates.second; ++it) {
              Word idB = it->second;
              if (idA <= idB)
                continue; // don't match with itself or with previous nodes (since idB will already have been compared to idA)
              if (refCounts[lev][idB] > includedNodeRefCount)
                continue; // Only compare to other 1 ref nodes

              // To avoid two identical edges, only add edges from low id to high id
              // (No need to compare idB to idA and adding another edge, as it would be the same edge)
#pragma omp critical
              {
                numLeavesTotal++;
                numMatchesTotal++;
                diffTotal++;
                edges.emplace_back(cluster::edge_t { (unsigned int)idA, idB, 1 });
                uniqueNodesChecker[idA] = false;
                uniqueNodesChecker[idB] = false;
              };
            }
          }
        } else {
          auto candidates = matchMaps[lev].equal_range(nAKey);
          for (auto it = candidates.first; it != candidates.second; ++it) {
            Word idB = it->second;
            if (idA <= idB)
              continue; // don't match with itself or with previous nodes (since idB will already have been compared to idA)
            if (refCounts[lev][idB] > includedNodeRefCount)
              continue; // Only compare to other 1 ref nodes
            // if (isParentOfClusterReps[idB])
            //     continue;

            // Check how similar this node actually is: Deep comparison (expensive!!)
            const octree_node_t& nB = m_octree.m_data[lev][idB];
            unsigned int diff = 0, numLeaves = 0;
            this->diff_subtrees(lev, lev, n, nB, maxAllowedDiff + 1, diff, numLeaves);
            // diff = this->countVoxelDifferences(lev, idA, idB);

            // Compare differences between children
            // for (int c = 0; c < 8; c++) {
            //     if (n.existsChild(c) && nB.existsChild(c)) {
            //         const auto &simNodesA = prevSimilarNodes.equal_range(idA);
            //         for (auto simIt = candidates.first; simIt != candidates.second; ++simIt) {
            //             if (simIt->first == idB) {
            //                 diff += it->second;
            //                 break;
            //             }
            //         }
            //         // else if not found
            //         auto it = std::find(simNodesA.begin(), simNodesA.end(), nB.children[c]);
            //         if (it != simNodesA.end()) { // if they are similar, add up the difference
            //             diff += it->second;
            //         } else { // if not similar, abort
            //             diff += maxAllowedDiff + 1;
            //             break;
            //         }
            //     }
            // }

            // For subtrees with few leaf nodes, diff should be relatively lower
            // --> If difference greater than avg amount of voxels in leaves, abort
            float maxAllowedSubtreeDiff = 4.0 * numLeaves; // * allowedLossyDiffFactor;
            //float maxAllowedSubtreeDiff = std::numeric_limits<float>::max();
#pragma omp critical
            if (diff <= maxAllowedDiff && diff < maxAllowedSubtreeDiff) 
            {
              // curSimilarNodes.insert()

              numLeavesTotal += numLeaves;
              numMatchesTotal++;
              diffTotal += diff;

              // Weights are similarity, so the inverse of the difference. Difference = dissimilarity
              // Todo: Difference is currently linearly converted to similarity. Could also try sqrt or log
              float sim = 1.0f - (float)diff / (maxAllowedDiff + 1.0f);

              // Normalize similarity, so that a max diff is at weight 0 and 1 diff is at weight 1
              // const float minSim = 1.0f / std::sqrt(maxDiff);
              // float normSim = (1.0f - minSim / sim) / (1.0f - minSim);
              // sim *=

              edges.emplace_back(cluster::edge_t { (unsigned int)idA, idB, sim });
              uniqueNodesChecker[idA] = false;
              uniqueNodesChecker[idB] = false;
            }
          }
        }
      }
      //  _stats.lSimNodes += _clock.now() - tSimNodeStart;

      // printf("Avg num of leaves: %.2f, avg diff: %.2f", (float) numLeavesTotal / (float) numMatchesTotal, (float) diffTotal / (float) numMatchesTotal);

      // Clustering stage:
      // - Any node might have one or more potential matches, however, we can only pick one
      // - We prefer to match nodes with a node that is referenced more than once
      // - Then, find which nodes are potential matches the most frequently
      printf("\n\tClustering %zu edges... ", edges.size());
      fflush(stdout);
      //auto tClusterStart = _clock.now();
      const std::vector<std::vector<unsigned int>> clusters = cluster::cluster_subgraphs(edges, lossyInflation, lev);
      //_stats.lClustering += _clock.now() - tClusterStart;
      printf(" Done (%zu clusters)! \n", clusters.size());
      fflush(stdout);

      //////// COMPARING CLUSTERS TO OTHER NODES ////////
      for (Word idA = 0; idA < m_octree.m_data[lev].size(); ++idA) {
        // Add all nodes with > threshold ref count to uniqueNodes
        if (refCounts[lev][idA] <= includedNodeRefCount 
          && uniqueNodesChecker.find(idA) != uniqueNodesChecker.end())
          continue;
        
        correspondences[idA] = (Word)uniqueNodes.size(); // the correspondence is this node itself
        uniqueNodes.push_back(m_octree.m_data[lev][idA]);
        // if (isParentOfClusterReps[idA])
        //     curClusterReps[idA] = true;
      }

      // Stats
      //_stats.nClusters += clusters.size();
      //_stats.nEdges += edges.size();
      size_t nNodesInClusters = 0;
      size_t nTotalVoxelDiff = 0;
      for (auto c : clusters) {
        //_stats.nClusteredNodes += c.size();

        // Compute total difference between all nodes in this cluster to its representative
        const auto& rep = m_octree.m_data[lev][c[0]];
        for (Word nbID : c) 
        {
          unsigned int diff = 0, numLeaves = 0;
          const auto& nB = m_octree.m_data[lev][nbID];
          this->diff_subtrees(lev, lev, rep, nB, maxAllowedDiff + 1, diff, numLeaves);
          // Voxel diff increases with number of references
          int numRefs = refCounts[lev][nbID];
          //_stats.totalLossyVoxelDifference += std::min(maxAllowedDiff, diff) * numRefs;
        }
      }

      // Replacing nodes from clusters
      for (unsigned int c = 0; c < clusters.size(); ++c) {
        // Representative node is put at index 0
        Word repId = clusters[c][0];
        Word repIdNew = uniqueNodes.size();

        curClusterReps[repIdNew] = true;

        // TODO: Merge cluster representative with node that has > includedNodeRefCount ref count, if similar one exists
        /*
        const Node &n = _data[lev][repId];
        uint64_t repKey = computeNodeHash(n, currentMatchDepth);

        // Check if there is an node with > 1 ref count similar to the representative
        auto candidates = matchMaps[lev].equal_range(repKey);
        for (auto it = candidates.first; it != candidates.second; ++it) {
            id_t idB = it->second;
            if (repId == idB) continue; // don't match with itself
            if (refCounts[lev][idB] == 1) continue; // Only compare to nodes with more than 1 references

            // Check how similar this node actually is
            const Node &nB = _data[lev][idB];
            unsigned int diff = 0;
            this->diffSubtrees(lev, lev, n, nB, lossyDiff + 1, diff);

            if (diff <= lossyDiff) { // Todo: Allowed loss should be lower here
                // Weights are similarity, so the inverse of the difference. Difference = dissimilarity
                repId = idB;
                repIdNew = correspondences[idB];
                // Todo: Find best match instead of first
                break;
            }
        }
        */

        // When representative is not replaced, add it as a unique node
        if (repIdNew == uniqueNodes.size()) {
          uniqueNodes.push_back(m_octree.m_data[lev][repId]);
          correspondences[repId] = repIdNew;
        }

        // The correspondence of all nodes in this cluster is the representative node
        for (const Word corId : clusters[c]) {
          correspondences[corId] = repIdNew;
        }
      }

      printf("Reduced %zu to %zu items\n", m_octree.m_data[lev].size(), uniqueNodes.size());

      /////////////////////////////////
      //// Replace previous level data
      m_octree.m_data[lev].clear();
      m_octree.m_data[lev].shrink_to_fit();
      uniqueNodes.shrink_to_fit();
      m_octree.m_data[lev] = uniqueNodes; // Replace all SVO nodes with the unique DAG nodes in this level
      m_octree.m_data[lev].shrink_to_fit();
      m_octree.m_node_count += m_octree.m_data[lev].size();
      curClusterReps.swap(prevClusterReps);
      curClusterReps.clear();

      /////////////////////////////////
      //// Update all pointers in the level above
      for (Word i = 0; i < m_octree.m_data[lev - 1].size(); i++) {
        octree_node_t* bn = &m_octree.m_data[lev - 1][i];
        // For all children...
        for (int j = 0; j < 8; j++) {
          // If this child exists...
          if (bn->has_child(j)) 
          {
            // Set the child pointer to the unique node that replaced this child
            bn->children[j] = correspondences[bn->children[j]];
          }
        }
      }
    }

    //_stats.toLSVDAGTime = _clock.now() - ts;

    //printf("Lossy compressed from %zu to %zu nodes.\n", _stats.nNodesDAG, _nNodes);

    //_stats.nNodesDAG = _nNodes;

    //printf("OK! [%s]\n", sl::human_readable_duration(_stats.toLSVDAGTime).c_str());

#if 1
    this->sort_by_effective_ref_count(); // only for getting new ref counts
#endif

    this->to_dag(false); // filter out new identical nodes (small probability, but might as well check)
}