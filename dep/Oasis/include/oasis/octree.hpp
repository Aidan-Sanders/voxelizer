#pragma once
#ifndef OCTREE_HPP 
#define OCTREE_HPP 

#include "octree_node.hpp"
#include "octree_scene.hpp"
#include <vector>
#include <chrono>

// Can Remove 
#include <iostream>
#include <stack>
#include <glm/glm.hpp>
#include <mutex>
#include <future>

#include "threadpool.hpp"

// Type aliases
using node_data = std::vector<std::vector<octree_node_t>>;
using fvec3 = std::array<float, 3>;

// Optional reference wrapper for convenience
template<typename T>
using opt_ref = std::optional<std::reference_wrapper<std::vector<T>>>;

// Octree build state
enum build_state : uint8_t {
  STATE_EMPTY = 0, // Octree has no data
  STATE_SVO,       // Sparse Voxel Octree
  STATE_DAG,       // DAG compressed octree
  STATE_SDAG       // Symmetry-aware DAG
};

  struct statistics_t
  {
    using duration = std::chrono::duration<double>;
  
    // Node counts
    size_t total_voxels{0};
    size_t svo_node_count{0};
    size_t dag_node_count{0};
    size_t sdag_node_count{0};

    size_t last_level_svo_nodes{0};
    size_t last_level_dag_nodes{0};
    size_t last_level_sdag_nodes{0};

    // Memory & size info
    size_t simulated_encoded_svo_size{0};
    size_t memory_footprint_bytes{0};
    
    // Timings
    duration build_svo_duration{};
    duration build_dag_duration{};
    duration convert_to_dag_duration{};
    duration convert_to_lsdag_duration{};
    duration convert_to_sdag_duration{};
    duration hashing_duration{};
    duration similarity_nodes_duration{};
    duration clustering_duration{};
    duration cross_level_merge_duration{};
    
    // Cluster / optimization info
    size_t total_lossy_voxel_diff{0};
    size_t clustered_node_count{0};
    size_t cluster_count{0};
    size_t edge_count{0};
    size_t cross_level_merged_count{0};
  } ;

// Octree class
class octree 
{
private:
  // Only octree_builder and octree_exporter can modify private members
  friend class octree_builder;
  friend class octree_exporter;

private:
  // Octree structural data
  node_data    m_data;            // Per-level nodes storage
  aabb_t       m_bbox{};          // Axis-aligned bounding box of the octree
  double       m_root_side = 1.0; // Side length of root voxel cube
  uint32_t     m_levels = 0;      // Number of levels (root=0)

  // Octree counts
  size_t       m_voxel_count = 0; // Total voxels in octree
  size_t       m_node_count = 0;  // Total nodes (internal + leaf)
  size_t       m_leaf_count = 0;  // Number of leaf nodes

  // State & attributes
  build_state  m_state;           // Current build state
  bool         m_attributes;      // True if per-voxel attributes exist
  statistics_t m_stats;
public:
  /// Constructors

  // Default constructor (empty octree)
  octree();
  
  // Construct from existing data and statistics
  octree(const node_data &data, aabb_t bbox, double root_side, 
         uint32_t levels, statistics_t stats);

  octree(const octree& other);                      // copy constructor
  octree& operator=(const octree& other) = default; // copy assignment

  /// Getters 

  // Returns the axis-aligned bounding box (AABB) of the octree.
  // Used to query the spatial extent of the octree in world space.
  [[nodiscard]] const aabb_t& bbox() const noexcept { return m_bbox; }
  
  // Returns the side length of the root octree cube.
  // Useful for scaling and computing voxel sizes.
  [[nodiscard]] double root_side() const noexcept { return m_root_side; }
  
  // Returns the number of levels in the octree.
  // Level 0 is the root; higher levels correspond to finer subdivisions.
  [[nodiscard]] uint32_t level_count() const noexcept { return m_levels; }
  
  // Returns the total number of voxels stored in this octree.
  // Includes all levels and leaf nodes.
  [[nodiscard]] size_t voxel_count() const noexcept { return m_voxel_count; }
  
  // Returns the total number of octree nodes (internal + leaves).
  // Useful for memory estimation or performance profiling.
  [[nodiscard]] size_t node_count() const noexcept { return m_node_count; }
  
  // Returns the number of leaf nodes in the octree (finest level).
  // Leaf nodes correspond to actual stored voxel data.
  [[nodiscard]] size_t leaf_count() const noexcept { return m_leaf_count; }
  
  // Returns whether the octree stores additional per-voxel attributes
  // (e.g., color, density, or other metadata).
  [[nodiscard]] bool has_attributes() const noexcept { return m_attributes; }
  
  // Returns a const reference to the underlying node data structure.
  // Allows read-only access to all nodes for traversal or analysis
  [[nodiscard]] const node_data& data() const noexcept { return m_data; }
  
  // Returns the current build state of the octree.
  // Can be Empty, SVO, DAG, or SDAG, indicating the stage of processing.
  [[nodiscard]] build_state state() const noexcept { return m_state; }
};

// Octree Builder class
// Uses the Octree class and builds octree
class octree_builder 
{
private:
  scene_t m_scene; // Our Scene Mesh
  octree m_octree; // Our Octree
  std::chrono::high_resolution_clock::time_point m_start_time;

public:
  explicit octree_builder(const scene_t& scene);

  octree_builder() = default;

  void build_svo(uint8_t levels, 
                 bool internal_call = false, 
                 opt_ref<fvec3> leaves_centers = std::nullopt, 
                 bool attributes = false);

  void build_svo_AVX(uint8_t levels, 
                 bool internal_call = false, 
                 opt_ref<fvec3> leaves_centers = std::nullopt, 
                 bool attributes = false);

  void build_dag(uint32_t levels,
                uint32_t step_level,
                bool verbose = false,
                bool attributes = false);

  void to_dag(bool internal_call = false);

  // Symmetry Dag
  void to_sdag(bool internal_call = false, 
               bool skip_symmetry = false);
  
  // Symmetry Dag
  void to_sdag_canonical();

  void initialize_children_levels();

  uint32_t remove_empty_nodes();

  



  void build_svo_with_attrs(
    uint32_t levels, 
    bool internal_call = false, 
    opt_ref<fvec3> leaves_centers = std::nullopt, 
    bool attributes = false);
    
 
  
  
  
  

 

  inline octree& data() { return m_octree; }  

  void invert_invs(octree_node_t& n, int lev, bool in_x, bool in_y, bool in_z);

  size_t get_memory_footprint();

  void propagate_yuv();

  void export_color_palette(const char* filename);

// Extension
uint64_t compute_node_hash(const octree_node_t& node, unsigned int depth, std::vector<uint64_t>& childHashes);

void build_multimap(
    unsigned int depth,
    std::vector<std::multimap<uint64_t, Word>>& matchMaps,
    std::vector<std::vector<uint64_t>>& hashes,
    unsigned int levStart,
    unsigned int levEnd);

inline void build_multimap(unsigned int depth, std::vector<std::multimap<uint64_t, Word>> &matchMaps, std::vector<std::vector<uint64_t>> &hashes) {
    this->build_multimap(depth, matchMaps, hashes, 1, m_octree.m_levels);
};


std::vector<std::vector<Word>> sort_by_effective_ref_count();
size_t count_voxel_differences(uint32_t level, uint32_t lhs, uint32_t rhs);

void diff_subtrees(
    unsigned int levA,
    unsigned int levB,
    const octree_node_t& nA, // Should be in a lower level than b
    const octree_node_t& nB, // Should be in a higher level than a,
    const unsigned int abortThreshold, // return before full comparison is finished if diff exceeds this number
    unsigned int& accumulator,
    unsigned int& numLeaves);

  void to_lossy_dag(float lossyInflation, float allowedLossyDiffFactor, int includedNodeRefCount);

enum children_index
{
  PXPYPZ = 7,
  PXPYNZ = 6,
  PXNYPZ = 5,
  PXNYNZ = 4,
  NXPYPZ = 3,
  NXPYNZ = 2,
  NXNYPZ = 1,
  NXNYNZ = 0
};

template<typename SDF>
void build_svo_from_sdf(SDF sdf, uint32_t levels, aabb_t aabb, bool internal_call = true) {
    if (!internal_call) {
        std::cout << "Building SVO from SDF..." << std::endl;
    }

    m_octree.m_bbox = aabb;
    m_octree.m_levels = levels;

    using Vec3 = std::array<float, 3>;
    // Compute root side length
    
    Vec3 sides;
    for (uint8_t i = 0; i < 3; ++i)
        sides[i] = (0.5f * (m_octree.m_bbox.max[i] - m_octree.m_bbox.min[i])) * 2.0f;
    m_octree.m_root_side = std::max({sides[0], sides[1], sides[2]});

    // Set octree data Root
    m_octree.m_data.resize(m_octree.m_levels);
    m_octree.m_data[0].emplace_back();

    struct queue_item_t {
        queue_item_t(int id, uint8_t lvl, Vec3 c) : index(id), level(lvl), center(c) {}
        int index;
        uint8_t level;
        Vec3 center;
    };

    std::stack<queue_item_t> queue;
    std::array<Vec3, 8> children_centers;

    // Push root node
    Vec3 bbox_center;
    for (int i = 0; i < 3; ++i)
        bbox_center[i] = 0.5 * (m_octree.m_bbox.min[i] + m_octree.m_bbox.max[i]);
    queue.push(queue_item_t(0, 0, bbox_center));

    // Traverse
    while (!queue.empty()) {
        const queue_item_t qi = queue.top(); queue.pop();

     
          float k = float(m_octree.m_root_side) / float(1U << (qi.level + 2));

      for (int c = 0; c < 8; ++c)
      {
        children_centers[c][0] = qi.center[0] + ((c & 1) ? +k : -k);
        children_centers[c][1] = qi.center[1] + ((c & 2) ? +k : -k);
        children_centers[c][2] = qi.center[2] + ((c & 4) ? +k : -k);
      }

        octree_node_t& node = m_octree.m_data[qi.level][qi.index];

        for (int i = 7; i >= 0; --i) {
            Vec3 pos = children_centers[i];
            float dist = sdf(pos[0], pos[1], pos[2]);
            if (dist <= k) {
                // Mark child as present
                node.children_bitmask |= (1u << i);

                if (!node.has_child_ptr(i) && (qi.level < (m_octree.m_levels - 1))) {
                    node.children[i] = static_cast<int>(m_octree.m_data[qi.level + 1].size());
                    m_octree.m_data[qi.level + 1].emplace_back();
                    m_octree.m_node_count++;
                }

                if ((qi.level + 1U) < m_octree.m_levels) {
                    queue.push(queue_item_t(node.children[i], qi.level + 1, children_centers[i]));
                } 
            }
        }
    }
}

// Crash!
template<typename IntersectTest>
void build_dag_from_intersect(
    IntersectTest intersect_test,
    aabb_t bbox,
    uint32_t levels,
    uint32_t step_level,
    bool verbose = false,
    bool attributes = false)
{
    std::vector<std::array<float, 3>> leaves_centers;

    uint32_t step_levels = step_level + 1u;
    build_svo_from_intersect(intersect_test, step_levels, bbox, &leaves_centers, true);

    // Correct half-size at the step level
    float half_side = m_octree.m_root_side / float(1u << (step_levels + 1));

    // Precompute 8 offsets for children
    std::array<std::array<float, 3>, 8> corners;
    for (int c = 0; c < 8; ++c) {
        corners[c] = {
            ((c & 1) ? +half_side : -half_side),
            ((c & 2) ? +half_side : -half_side),
            ((c & 4) ? +half_side : -half_side)
        };
    }

    std::mutex map_mutex;
    std::unordered_map<uint32_t, std::unique_ptr<octree_builder>> leaves_builders;

    thread_pool pool(std::thread::hardware_concurrency());
    std::vector<std::future<void>> futures;

    const auto& last_level_nodes = m_octree.m_data[step_levels - 1];

    for (size_t i = 0; i < last_level_nodes.size(); ++i) {
        for (int j = 0; j < 8; ++j) {
            if (!last_level_nodes[i].has_child(j)) continue;

            futures.push_back(pool.enqueue([&, i, j] {
                std::array<float, 3> center;
                for (int k = 0; k < 3; ++k)
                    center[k] = leaves_centers[i][k] + corners[j][k];

                scene_t subscene = m_scene;
                for (int k = 0; k < 3; ++k) {
                    subscene.m_aabb.min[k] = center[k] - half_side;
                    subscene.m_aabb.max[k] = center[k] + half_side;
                }

                auto builder = std::make_unique<octree_builder>(subscene);
                builder->build_svo_from_intersect(intersect_test, levels - step_levels, subscene.m_aabb, nullptr, true);
                builder->to_dag(true);

                std::lock_guard<std::mutex> lock(map_mutex);
                leaves_builders[i * 8 + j] = std::move(builder);
            }));
        }
    }

    for (auto& f : futures) f.get();

    // Resize DAG to full levels
    m_octree.m_data.resize(levels);
    m_octree.m_levels = levels;

    // Merge leaf sub-DAGs
    for (size_t i = 0; i < last_level_nodes.size(); ++i) {
        for (int j = 0; j < 8; ++j) {
            if (!last_level_nodes[i].has_child(j)) continue;
            auto it = leaves_builders.find(i * 8 + j);
            if (it == leaves_builders.end()) continue;

            const octree& oct = it->second->data();
            m_octree.m_data[step_levels - 1][i].children[j] = (Word)m_octree.m_data[step_levels].size();

            for (uint32_t k = step_levels; k < levels; ++k) {
                std::vector<octree_node_t> adjusted_nodes = oct.m_data[k - step_levels];

                if (k < levels - 1) {
                    Word offset = (Word)m_octree.m_data[k + 1].size();
                    for (octree_node_t& node : adjusted_nodes) {
                        for (int n = 0; n < 8; ++n)
                            if (node.has_child_ptr(n))
                                node.children[n] += offset;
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


template<typename IntersectTest>
void build_svo_from_intersect(IntersectTest intersect_test,
                              uint32_t levels,
                              aabb_t aabb,
                              std::vector<std::array<float, 3>>* leaves_centers = nullptr, 
                              bool internal_call = true) 
{
    if (!internal_call) {
        std::cout << "Building SVO from intersection test..." << std::endl;
    }

    m_octree.m_bbox   = aabb;
    m_octree.m_levels = levels;

    using Vec3 = std::array<float, 3>;

    // Root side length (longest axis of AABB)
    Vec3 sides;
    for (int i = 0; i < 3; ++i)
        sides[i] = m_octree.m_bbox.max[i] - m_octree.m_bbox.min[i];
    m_octree.m_root_side = std::max({sides[0], sides[1], sides[2]});

    // Init root
    m_octree.m_data.clear();
    m_octree.m_data.resize(m_octree.m_levels);
    m_octree.m_data[0].emplace_back();

    struct queue_item_t {
        int index;
        uint8_t level;
        Vec3 center;
    };

    std::stack<queue_item_t> queue;
    std::array<Vec3, 8> children_centers;

    // Push root node center
    Vec3 bbox_center;
    for (int i = 0; i < 3; ++i)
        bbox_center[i] = 0.5f * (m_octree.m_bbox.min[i] + m_octree.m_bbox.max[i]);
    queue.push({0, 0, bbox_center});

    // Traverse
    while (!queue.empty()) {
        queue_item_t qi = queue.top();
        queue.pop();

        // Half-size of children at this level
        float half = float(m_octree.m_root_side) / float(1u << (qi.level + 2));

        // Precompute children centers
        for (int c = 0; c < 8; ++c) {
            children_centers[c][0] = qi.center[0] + ((c & 1) ? +half : -half);
            children_centers[c][1] = qi.center[1] + ((c & 2) ? +half : -half);
            children_centers[c][2] = qi.center[2] + ((c & 4) ? +half : -half);
        }

        octree_node_t& node = m_octree.m_data[qi.level][qi.index];

        for (int i = 7; i >= 0; --i) {
            Vec3 pos = children_centers[i];

            // Ask: does voxel cube (center=pos, half=half) intersect the shape?
            if (intersect_test(glm::vec3(pos[0], pos[1], pos[2]), half)) {
                node.children_bitmask |= (1u << i);

                if (!node.has_child_ptr(i) && qi.level < (m_octree.m_levels - 1)) {
                    node.children[i] = (int)m_octree.m_data[qi.level + 1].size();
                    m_octree.m_data[qi.level + 1].emplace_back();
                    m_octree.m_node_count++;

                  if (leaves_centers && qi.level == m_octree.m_levels - 2)
                    leaves_centers->emplace_back(children_centers[i]);
                }

                if (qi.level + 1U < m_octree.m_levels) {
                    queue.push({node.children[i], uint8_t(qi.level + 1), children_centers[i]});
                }
            }
        }
    }
}

};

class octree_exporter 
{
public:
  static bool to_obj(const octree& tree, const std::string& path);
  static bool to_vox(const octree& tree, const std::string& path);

private:
  //static void write_obj_voxel(std::ofstream& out, const fvec3& center, float size);
  static void write_vox_chunk(std::ofstream& out, const std::string& chunk_id, const std::vector<uint8_t>& data);
};



#endif // OCTREE_HPP