#include "oasis/octree_editor.hpp"

/*
// 1-indexed Octree. - For UDAG
class octree_editor 
{
  std::vector<std::array<int, 8>> m_nodes;

  std::optional<size_t> duplicate_child(size_t parent_index, size_t child_index);
  
  std::optional<size_t> subdivide_child(size_t parent_index, size_t child_index);


};




inline constexpr auto combine_recursion = [](
  auto combine_recursion,
  auto& node_pool,
  size_t i, size_t j,
  bool overwrite
) -> lf::task<void>
{

  auto& node_i = node_pool.m_nodes[i];
  const auto& node_j = node_pool.m_nodes[j];

  std::array<size_t, 8> fork_indices{};
  size_t fork_count = 0;

  for (size_t k = 0; k < 8; ++k) {
    int& child_i = node_i.children[k];
    int child_j = node_j.children[k];

    if (child_j == 0)
      continue;

    if (child_i == 0) {
      child_i = child_j;
      continue;
    }

    if (overwrite) {
      if (child_j < 0) {
        child_i = child_j;
        continue;
      }
      if (child_i < 0) {
        if (child_j > 0) {
          int child_node_id = node_pool.m_nodes[i].children[k];
          if (child_node_id > 0) {
            // Create a new node with all children pointing to the existing child node
            node_pool.m_nodes.push_back(node_t<int>{{
              child_node_id, child_node_id, child_node_id, child_node_id, 
              child_node_id, child_node_id, child_node_id, child_node_id
            }});
    
            node_pool.m_nodes[i].children[k] = static_cast<int>(node_pool.m_nodes.size());

            child_i = static_cast<int>(node_pool.m_nodes.size());
            fork_indices[fork_count++] = k;
          }
          continue;
        } else {
          child_i = child_j;
          continue;
        }
      }
    } else {
      if (child_i < 0) continue;
      if (child_j < 0) {
        // Subdivide
        int child_node_id = node_pool.m_nodes[j].children[k];
        if (child_node_id > 0) {
            // Create a new node with all children pointing to the existing child node
            node_pool.m_nodes.push_back(node_t<int>{{
                child_node_id, child_node_id, child_node_id, child_node_id, 
                child_node_id, child_node_id, child_node_id, child_node_id
            }});
    
            node_pool.m_nodes[j].children[k] = static_cast<int>(node_pool.m_nodes.size());
            int sv1_idx = node_pool.m_nodes.size();
            
            // Duplicate
            child_node_id = node_pool.m_nodes[i].children[k];
            if (child_node_id > 0) {
              // Create a duplicate of the child node and append it to the node list
              node_pool.m_nodes.push_back(node_pool.m_nodes[child_node_id - 1]);
              node_pool.m_nodes[i].value()[k] = static_cast<int>(node_pool.m_nodes.size());
              int sv0_idx = node_pool.m_nodes.size();
              child_i = static_cast<int>(sv0_idx);
              child_j = static_cast<int>(sv1_idx);
              fork_indices[fork_count++] = k;
            }
        }
        continue;
      }
    }

    if (child_i > 0 && child_j > 0) {
      int child_node_id = node_pool.m_nodes[i].children[k];
      if (child_node_id > 0) {
        // Create a duplicate of the child node and append it to the node list
        node_pool.m_nodes.push_back(node_pool.m_nodes[child_node_id - 1]);
        node_pool.m_nodes[i].value()[k] = static_cast<int>(node_pool.m_nodes.size());
        child_i = static_cast<int>(node_pool.m_nodes.size());
        fork_indices[fork_count++] = k;
      }
    }
  }
 
  for (size_t count = 0; count < fork_count; ++count) 
  {
    size_t idx = fork_indices[count];
    int child_i = node_i.children[idx];
    int child_j = node_j.children[idx];

    if (count == fork_count)
      co_await lf::fork[combine_recursion](node_pool, child_i - 1, child_j - 1, overwrite);
    else
      co_await lf::call[combine_recursion](node_pool, child_i - 1, child_j - 1, overwrite);
  }

  co_await lf::join;
};





// Function to duplicate a child node (subvoxel)
std::optional<size_t> node_pool_editor::duplicate_child(
  size_t parent_index, size_t child_index) 
{
  int child_node_id = m_nodes[parent_index].children[child_index];
  if (child_node_id > 0) {
    // Create a duplicate of the child node and append it to the node list
    m_nodes.push_back(m_nodes[child_node_id - 1]);
    m_nodes[parent_index].value()[child_index] = static_cast<int>(m_nodes.size());
    return m_nodes.size();
  }
  return std::nullopt;
}

// Function to subdivide a child node (subvoxel)
std::optional<size_t> node_pool_editor::subdivide_child(
  size_t parent_index, size_t child_index) 
{
  int child_node_id = m_nodes[parent_index].children[child_index];
  if (child_node_id > 0) {
    // Create a new node with all children pointing to the existing child node
    m_nodes.push_back(node_t<int>{{
      child_node_id, child_node_id, child_node_id, child_node_id, 
      child_node_id, child_node_id, child_node_id, child_node_id
    }});

    m_nodes[parent_index].children[child_index] = static_cast<int>(m_nodes.size());
    return m_nodes.size();
  }
  return std::nullopt;
}


void node_pool_editor::combine(lf::lazy_pool* lazy_pool, node_pool other, bool overwrite, bool recompress) 
{
  size_t size = get_nodes().size();

  node_pool other_clone = other;
  other_clone.shift_indexes(size);

  m_nodes.insert(m_nodes.end(), 
       other_clone.m_nodes.begin(), 
       other_clone.m_nodes.end());

#ifdef PRINT_TIME
  auto function_start = std::chrono::high_resolution_clock::now();
#endif 
  
  //lf::sync_wait(*lazy_pool, combine_recursion, *this, 0, size, overwrite);
  recursive_combine(overwrite, 0, size);

#ifdef PRINT_TIME
  auto function_end = std::chrono::high_resolution_clock::now();
  auto function_interval = duration_cast<std::chrono::nanoseconds>(function_end-function_start);
  std::cout << "execution time: " << function_interval.count() << " nanoseconds"  << std::endl;
#endif
  if (recompress) compress();
}
*/