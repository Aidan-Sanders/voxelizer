
// Only works for UDAG
#ifdef AAA 
class editor 
{
  void combine(octree other, bool overwrite, bool recompress);

  void subtract(octree other, bool recompress);

  octree from_sdf(size_t depth, std::function<bool(std::array<float, 3>, float)> intersect_test);

  std::optional<size_t> duplicate_child(size_t parent_index, size_t child_index);

  std::optional<size_t> subdivide_child(size_t parent_index, size_t child_index);

private:
  void recursive_combine(bool overwrite, size_t parent_index, size_t child_index);

  void recursive_subtract(size_t parent_index, size_t child_index);

  int recursive_sdf(octree& pool, 
                    std::array<float, 3> min, 
                    size_t size, 
                    std::function<bool(std::array<float, 3>, float)>& intersect_test, 
                    float rscale, 
                    std::unordered_map<node_t<int>, int>& dedup);
};

//using node_data = std::vector<std::vector<node_t>>;
// most likely would need to read level and index node index i j

void editor::recursive_combine(bool overwrite, size_t i, size_t j) 
{
  // Iterate over the 8 children of the octree node
  for (size_t k = 0; k < 8; ++k) 
  {
    int sv0 = m_nodes[i].children[k]; // Child in the existing node
    int sv1 = m_nodes[j].children[k]; // Child in the new node being merged

    // If the new node has no child at this index, skip processing
    if (sv1 == 0) {
      continue;
    }

    // If the existing node has no child at this index, adopt the new child
    if (sv0 == 0) {
      m_nodes[i].children[k] = sv1;
      continue;
    }

    if (overwrite) {
      // If the new child is a leaf, overwrite the existing child
      if (sv1 < 0) {
        m_nodes[i].children[k] = sv1;
        continue;
      }
      // If the existing child is a leaf and the new child is not, subdivide the existing child
      if (sv0 < 0) {
        if (sv1 > 0) {
          std::optional<size_t> sv0_idx = subdivide_child(i, k);
          if (!sv0_idx) {
            continue;
          }
          // Recursively merge the new child into the newly created subvoxel
          recursive_combine(overwrite, *sv0_idx - 1, sv1 - 1);
          continue;
        } else {
          m_nodes[i].children[k] = sv1;
        }
      }
    } else {
      // If the existing child is a leaf, keep it and skip merging
      if (sv0 < 0) continue;
      // If the new child is a leaf but the existing child is not, subdivide and duplicate
      if (sv1 < 0) {
        std::optional<size_t> sv1_idx = subdivide_child(j, k);
        std::optional<size_t> sv0_idx = duplicate_child(i, k);
        if (!sv0_idx || !sv1_idx) {
          //std::cerr << "Duplication Failed" << std::endl;
          continue; // Skip if duplication failed
        }
        // Recursively merge the newly subdivided children
        recursive_combine(overwrite, *sv0_idx - 1, *sv1_idx - 1);
        continue;
      }
    }

    // If both children are internal nodes, recursively merge them
    if (sv0 > 0 && sv1 > 0) {
      std::optional<size_t> sv0_idx = duplicate_child(i, k);
      if (!sv0_idx) {
        //std::cerr << "Duplication Failed" << std::endl;
        continue; // Skip if duplication failed
      }
      recursive_combine(overwrite, *sv0_idx - 1, sv1 - 1);
    }
  }
}
#endif 