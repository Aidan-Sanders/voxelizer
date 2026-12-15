#pragma once 
#ifndef OCTREE_NODE_HPP
#define OCTREE_NODE_HPP 

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <bit>
#include <algorithm>
#include <compare>
#include <ranges>

using Word = uint32_t;
static constexpr Word k_null_node = std::numeric_limits<Word>::max() - 1u;

enum children_idx 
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

enum direction_idx 
{
  PZ = 5,
  PY = 4,
  PX = 3,
  NZ = 2,
  NY = 1,
  NX = 0
};

struct octree_node_t
{
  // Color
  std::array<float, 3> yuv{}, rgb{};

  // Reference count
  uint32_t references = 1;

  // Octree structure
  std::array<Word, 8> children;
  std::array<uint32_t, 8> children_levels;
  uint8_t children_bitmask = 0;

  // Symmetry
  std::array<uint8_t, 3> children_mirrored_bitmask{};
  uint8_t invariant_bitmask = 0;
  uint8_t outside_mask = 0;

  enum invariant_bits : uint8_t {
    INV_X   = 0,
    INV_Y   = 1,
    INV_Z   = 2,
    INV_XY  = 3,
    INV_YZ  = 4,
    INV_XZ  = 5,
    INV_XYZ = 6
};


  octree_node_t()
  {
    children.fill(std::numeric_limits<Word>::max() - 1u);
    children_levels.fill(std::numeric_limits<uint32_t>::max());
  }

  bool operator==(const octree_node_t& other) const {
    if (children_bitmask != other.children_bitmask) return false;
    if (children[0] != other.children[0]) return false;
    if (children[1] != other.children[1]) return false;
    if (children[2] != other.children[2]) return false;
    if (children[3] != other.children[3]) return false;
    if (children[4] != other.children[4]) return false;
    if (children[5] != other.children[5]) return false;
    if (children[6] != other.children[6]) return false;
    if (children[7] != other.children[7]) return false;
    if (children_mirrored_bitmask[0] != other.children_mirrored_bitmask[0]) return false;
    if (children_mirrored_bitmask[1] != other.children_mirrored_bitmask[1]) return false;
    if (children_mirrored_bitmask[2] != other.children_mirrored_bitmask[2]) return false;
    
     for (int i = 0; i < 3; i++)
        if (yuv[i] != other.yuv[i])
            return false;

    //if (invariantBitmask != other.invariantBitmask) return false; - unneeded
    return true;
  }

  bool operator<(const octree_node_t& other) const {
    
    if (children_bitmask < other.children_bitmask) return true;
    else if (children_bitmask > other.children_bitmask) return false;
    
    if (children[0] < other.children[0]) return true;
    else if (children[0] > other.children[0]) return false;
    if (children[1] < other.children[1]) return true;
    else if (children[1] > other.children[1]) return false;
    if (children[2] < other.children[2]) return true;
    else if (children[2] > other.children[2]) return false;
    if (children[3] < other.children[3]) return true;
    else if (children[3] > other.children[3]) return false;
    if (children[4] < other.children[4]) return true;
    else if (children[4] > other.children[4]) return false;
    if (children[5] < other.children[5]) return true;
    else if (children[5] > other.children[5]) return false;
    if (children[6] < other.children[6]) return true;
    else if (children[6] > other.children[6]) return false;
    if (children[7] < other.children[7]) return true;
    else if (children[7] > other.children[7]) return false;

    if (children_mirrored_bitmask[0] < other.children_mirrored_bitmask[0]) return true;
    else if (children_mirrored_bitmask[0] > other.children_mirrored_bitmask[0]) return false;
    if (children_mirrored_bitmask[1] < other.children_mirrored_bitmask[1]) return true;
    else if (children_mirrored_bitmask[1] > other.children_mirrored_bitmask[1]) return false;
    if (children_mirrored_bitmask[2] < other.children_mirrored_bitmask[2]) return true;
    else if (children_mirrored_bitmask[2] > other.children_mirrored_bitmask[2]) return false;

    if (yuv[0] < other.yuv[0]) return true;
	  else if (yuv[0] > other.yuv[0]) return false;
	  if (yuv[1] < other.yuv[1]) return true;
	  else if (yuv[1] > other.yuv[1]) return false;
	  if (yuv[2] < other.yuv[2]) return true;
	  else if (yuv[2] > other.yuv[2]) return false;

    return false;
  }

  // Helpers
  [[nodiscard]] constexpr bool has_child(uint8_t id) const noexcept 
  {
    return (children_bitmask >> id) & 1u;
  }

  [[nodiscard]] constexpr bool has_child_ptr(int id) const noexcept 
  {
    return children[id] != (std::numeric_limits<Word>::max() - 1u);
  }

  [[nodiscard]] constexpr bool has_children() const noexcept 
  {
    return children_bitmask != 0;
  }

  [[nodiscard]] constexpr uint32_t children_count() const noexcept 
  {
    return std::popcount(children_bitmask);
  }

  constexpr void set_child_bit(uint8_t id) noexcept 
  {
    children_bitmask |= (1u << id);
  }

  constexpr void unset_child_bit(uint8_t id) noexcept 
  {
    children_bitmask &= ~(1u << id);
  }

   // Geometry / symmetry
    inline bool get_invariant_bit(int axis) const { return (invariant_bitmask & (1U << axis)) != 0; }
    inline void set_invariant_bit(int axis) { invariant_bitmask |= (1U << axis); }
    inline void unset_invariant_bit(int axis) { invariant_bitmask &= ~(1U << axis); }
    inline void inv_invariant_bit(int axis) { invariant_bitmask ^= (1U << axis); }

    inline bool get_child_mirror_bit(int axis, int childId) const { return (children_mirrored_bitmask[axis] & (1U << childId)) != 0; }
    inline void set_child_mirror_bit(int axis, int childId) { children_mirrored_bitmask[axis] |= (1U << childId); }
    inline void unset_child_mirror_bit(int axis, int childId) { children_mirrored_bitmask[axis] &= ~(1U << childId); }
    inline void inv_child_mirror_bit(int axis, int childId) { children_mirrored_bitmask[axis] ^= (1U << childId); }


    octree_node_t mirror(bool x, bool y, bool z, bool apply_to_children = true) const
{
    octree_node_t n = *this;

    // Mapping of child indices for mirroring along X/Y/Z
    auto mirror_index = [](int idx, bool mx, bool my, bool mz) -> int {
        int px = (idx & 4) != 0; // X+?
        int py = (idx & 2) != 0; // Y+?
        int pz = (idx & 1) != 0; // Z+?

        if (mx) px = !px;
        if (my) py = !py;
        if (mz) pz = !pz;

        return (px << 2) | (py << 1) | pz;
    };

    octree_node_t n2;
    n2.yuv = n.yuv; // Node color remains the same
    n2.references = n.references;
    n2.children_bitmask = n.children_bitmask;
    n2.children_levels = n.children_levels;
    n2.invariant_bitmask = n.invariant_bitmask;
    n2.outside_mask = n.outside_mask;

    for (int c = 0; c < 3; ++c)
        n2.children_mirrored_bitmask[c] = n.children_mirrored_bitmask[c];

    // Swap children and mirrored bits
    for (int i = 0; i < 8; ++i)
    {
        int mi = mirror_index(i, x, y, z);
        n2.children[mi] = n.children[i];
        for (int c = 0; c < 3; ++c)
            if ((n.children_mirrored_bitmask[c] >> i) & 1)
                n2.children_mirrored_bitmask[c] |= 1U << mi;
    }

    // Apply child mirroring bits
    if (apply_to_children)
    {
        for (unsigned int i = 0; i < 8; ++i)
        {
            if (n2.has_child_ptr(i))
            {
                if (x) n2.inv_child_mirror_bit(0, i);
                if (y) n2.inv_child_mirror_bit(1, i);
                if (z) n2.inv_child_mirror_bit(2, i);
            }
        }
    }

    return n2;
}
#ifdef AAA 
octree_node_t mirror(bool x, bool y, bool z, bool apply_to_children = true) const 
{	
	octree_node_t n = *this;
	if (x) {
		octree_node_t n2;
		if (n.children_bitmask & (1 << PXPYPZ)) n2.children_bitmask |= 1U << NXPYPZ;
		if (n.children_bitmask & (1 << PXPYNZ)) n2.children_bitmask |= 1U << NXPYNZ;
		if (n.children_bitmask & (1 << PXNYPZ)) n2.children_bitmask |= 1U << NXNYPZ;
		if (n.children_bitmask & (1 << PXNYNZ)) n2.children_bitmask |= 1U << NXNYNZ;
		if (n.children_bitmask & (1 << NXPYPZ)) n2.children_bitmask |= 1U << PXPYPZ;
		if (n.children_bitmask & (1 << NXPYNZ)) n2.children_bitmask |= 1U << PXPYNZ;
		if (n.children_bitmask & (1 << NXNYPZ)) n2.children_bitmask |= 1U << PXNYPZ;
		if (n.children_bitmask & (1 << NXNYNZ)) n2.children_bitmask |= 1U << PXNYNZ;
		for (unsigned int i = 0; i < 3; ++i) {
			if (n.children_mirrored_bitmask[i] & (1U << PXPYPZ)) n2.children_mirrored_bitmask[i] |= 1U << NXPYPZ;
			if (n.children_mirrored_bitmask[i] & (1U << PXPYNZ)) n2.children_mirrored_bitmask[i] |= 1U << NXPYNZ;
			if (n.children_mirrored_bitmask[i] & (1U << PXNYPZ)) n2.children_mirrored_bitmask[i] |= 1U << NXNYPZ;
			if (n.children_mirrored_bitmask[i] & (1U << PXNYNZ)) n2.children_mirrored_bitmask[i] |= 1U << NXNYNZ;
			if (n.children_mirrored_bitmask[i] & (1U << NXPYPZ)) n2.children_mirrored_bitmask[i] |= 1U << PXPYPZ;
			if (n.children_mirrored_bitmask[i] & (1U << NXPYNZ)) n2.children_mirrored_bitmask[i] |= 1U << PXPYNZ;
			if (n.children_mirrored_bitmask[i] & (1U << NXNYPZ)) n2.children_mirrored_bitmask[i] |= 1U << PXNYPZ;
			if (n.children_mirrored_bitmask[i] & (1U << NXNYNZ)) n2.children_mirrored_bitmask[i] |= 1U << PXNYNZ;
		}
		n2.children[PXPYPZ] = n.children[NXPYPZ];
		n2.children[PXPYNZ] = n.children[NXPYNZ];
		n2.children[PXNYPZ] = n.children[NXNYPZ];
		n2.children[PXNYNZ] = n.children[NXNYNZ];
		n2.children[NXPYPZ] = n.children[PXPYPZ];
		n2.children[NXPYNZ] = n.children[PXPYNZ];
		n2.children[NXNYPZ] = n.children[PXNYPZ];
		n2.children[NXNYNZ] = n.children[PXNYNZ];
		n = n2;
	}

	if (y) {
		octree_node_t n2;
		if (n.children_bitmask & (1 << PXPYPZ)) n2.children_bitmask |= 1U << PXNYPZ;
		if (n.children_bitmask & (1 << PXPYNZ)) n2.children_bitmask |= 1U << PXNYNZ;
		if (n.children_bitmask & (1 << PXNYPZ)) n2.children_bitmask |= 1U << PXPYPZ;
		if (n.children_bitmask & (1 << PXNYNZ)) n2.children_bitmask |= 1U << PXPYNZ;
		if (n.children_bitmask & (1 << NXPYPZ)) n2.children_bitmask |= 1U << NXNYPZ;
		if (n.children_bitmask & (1 << NXPYNZ)) n2.children_bitmask |= 1U << NXNYNZ;
		if (n.children_bitmask & (1 << NXNYPZ)) n2.children_bitmask |= 1U << NXPYPZ;
		if (n.children_bitmask & (1 << NXNYNZ)) n2.children_bitmask |= 1U << NXPYNZ;
		for (unsigned int i = 0; i < 3; ++i) {
			if (n.children_mirrored_bitmask[i] & (1U << PXPYPZ)) n2.children_mirrored_bitmask[i] |= 1U << PXNYPZ;
			if (n.children_mirrored_bitmask[i] & (1U << PXPYNZ)) n2.children_mirrored_bitmask[i] |= 1U << PXNYNZ;
			if (n.children_mirrored_bitmask[i] & (1U << PXNYPZ)) n2.children_mirrored_bitmask[i] |= 1U << PXPYPZ;
			if (n.children_mirrored_bitmask[i] & (1U << PXNYNZ)) n2.children_mirrored_bitmask[i] |= 1U << PXPYNZ;
			if (n.children_mirrored_bitmask[i] & (1U << NXPYPZ)) n2.children_mirrored_bitmask[i] |= 1U << NXNYPZ;
			if (n.children_mirrored_bitmask[i] & (1U << NXPYNZ)) n2.children_mirrored_bitmask[i] |= 1U << NXNYNZ;
			if (n.children_mirrored_bitmask[i] & (1U << NXNYPZ)) n2.children_mirrored_bitmask[i] |= 1U << NXPYPZ;
			if (n.children_mirrored_bitmask[i] & (1U << NXNYNZ)) n2.children_mirrored_bitmask[i] |= 1U << NXPYNZ;
		}
		n2.children[PXPYPZ] = n.children[PXNYPZ];
		n2.children[PXPYNZ] = n.children[PXNYNZ];
		n2.children[PXNYPZ] = n.children[PXPYPZ];
		n2.children[PXNYNZ] = n.children[PXPYNZ];
		n2.children[NXPYPZ] = n.children[NXNYPZ];
		n2.children[NXPYNZ] = n.children[NXNYNZ];
		n2.children[NXNYPZ] = n.children[NXPYPZ];
		n2.children[NXNYNZ] = n.children[NXPYNZ];
		n = n2;
	}

	if (z) {
		octree_node_t n2;
		if (n.children_bitmask & (1 << PXPYPZ)) n2.children_bitmask |= 1U << PXPYNZ;
		if (n.children_bitmask & (1 << PXPYNZ)) n2.children_bitmask |= 1U << PXPYPZ;
		if (n.children_bitmask & (1 << PXNYPZ)) n2.children_bitmask |= 1U << PXNYNZ;
		if (n.children_bitmask & (1 << PXNYNZ)) n2.children_bitmask |= 1U << PXNYPZ;
		if (n.children_bitmask & (1 << NXPYPZ)) n2.children_bitmask |= 1U << NXPYNZ;
		if (n.children_bitmask & (1 << NXPYNZ)) n2.children_bitmask |= 1U << NXPYPZ;
		if (n.children_bitmask & (1 << NXNYPZ)) n2.children_bitmask |= 1U << NXNYNZ;
		if (n.children_bitmask & (1 << NXNYNZ)) n2.children_bitmask |= 1U << NXNYPZ;
		for (unsigned int i = 0; i < 3; ++i) {
			if (n.children_mirrored_bitmask[i] & (1U << PXPYPZ)) n2.children_mirrored_bitmask[i] |= 1U << PXPYNZ;
			if (n.children_mirrored_bitmask[i] & (1U << PXPYNZ)) n2.children_mirrored_bitmask[i] |= 1U << PXPYPZ;
			if (n.children_mirrored_bitmask[i] & (1U << PXNYPZ)) n2.children_mirrored_bitmask[i] |= 1U << PXNYNZ;
			if (n.children_mirrored_bitmask[i] & (1U << PXNYNZ)) n2.children_mirrored_bitmask[i] |= 1U << PXNYPZ;
			if (n.children_mirrored_bitmask[i] & (1U << NXPYPZ)) n2.children_mirrored_bitmask[i] |= 1U << NXPYNZ;
			if (n.children_mirrored_bitmask[i] & (1U << NXPYNZ)) n2.children_mirrored_bitmask[i] |= 1U << NXPYPZ;
			if (n.children_mirrored_bitmask[i] & (1U << NXNYPZ)) n2.children_mirrored_bitmask[i] |= 1U << NXNYNZ;
			if (n.children_mirrored_bitmask[i] & (1U << NXNYNZ)) n2.children_mirrored_bitmask[i] |= 1U << NXNYPZ;
		}
		n2.children[PXPYPZ] = n.children[PXPYNZ];
		n2.children[PXPYNZ] = n.children[PXPYPZ];
		n2.children[PXNYPZ] = n.children[PXNYNZ];
		n2.children[PXNYNZ] = n.children[PXNYPZ];
		n2.children[NXPYPZ] = n.children[NXPYNZ];
		n2.children[NXPYNZ] = n.children[NXPYPZ];
		n2.children[NXNYPZ] = n.children[NXNYNZ];
		n2.children[NXNYNZ] = n.children[NXNYPZ];
		n = n2;
	}

	if (apply_to_children) {
		for (unsigned int i = 0; i < 8; ++i) {
			if (n.has_child_ptr(i)) {
				if (x) n.inv_child_mirror_bit(0,i);
				if (y) n.inv_child_mirror_bit(1,i);
				if (z) n.inv_child_mirror_bit(2,i);
			}
		}
	}

	return n;
}
#endif 


  octree_node_t get_canonical(bool &x, bool &y, bool &z) const 
  {
	  octree_node_t nc = *this, ntmp;
	  x = false; y = false; z = false;

	  // X
	  ntmp = mirror(true, false, false);
	  if (ntmp.children_bitmask < nc.children_bitmask) {
		  nc = ntmp;
		  x = true; y = false; z = false;
	  }

	  // Y
	  ntmp = mirror(false, true, false);
	  if (ntmp.children_bitmask < nc.children_bitmask) {
		  nc = ntmp;
		  x = false; y = true; z = false;
	  }

	  // Z
	  ntmp = mirror(false, false, true);
	  if (ntmp.children_bitmask < nc.children_bitmask) {
		  nc = ntmp;
		  x = false; y = false; z = true;
	  }

	  // XY
	  ntmp = mirror(true, true, false);
	  if (ntmp.children_bitmask < nc.children_bitmask) {
		  nc = ntmp;
		  x = true; y = true; z = false;
	  }

	  // XZ
	  ntmp = mirror(true, false, true);
	  if (ntmp.children_bitmask < nc.children_bitmask) {
		  nc = ntmp;
		  x = true; y = false; z = true;
	  }

	  // YZ
	  ntmp = mirror(false, true, true);
	  if (ntmp.children_bitmask < nc.children_bitmask) {
		  nc = ntmp;
		  x = false; y = true; z = true;
	  }

	  // XYZ
	  ntmp = mirror(true, true, true);
	  if (ntmp.children_bitmask < nc.children_bitmask) {
		  nc = ntmp;
		  x = true; y = true; z = true;
	  }
	  return nc;
  }










  constexpr bool is_axis_invariant(uint8_t axis) const 
  { 
    return (invariant_bitmask & (1u << axis)) != 0u; 
  }

  constexpr void set_axis_invariant(uint8_t axis) 
  {
    invariant_bitmask |= (1u << axis); 
  }

  constexpr void unset_axis_invariant(uint8_t axis) 
  { 
    invariant_bitmask &= ~(1u << axis); 
  }

  constexpr void toggle_axis_invariant(uint8_t axis) 
  { 
    invariant_bitmask ^= (1u << axis); 
  }

  constexpr bool is_child_mirrored(uint8_t axis, uint8_t child_id) const 
  { 
    return (children_mirrored_bitmask[axis] & (1u << child_id)) != 0u; 
  }

  constexpr void set_child_mirrored(uint8_t axis, uint8_t child_id) 
  { 
    children_mirrored_bitmask[axis] |= (1u << child_id); 
  }

  constexpr void unset_child_mirrored(uint8_t axis, uint8_t child_id) 
  { 
    children_mirrored_bitmask[axis] &= ~(1u << child_id); 
  }

  constexpr void toggle_child_mirrored(uint8_t axis, uint8_t child_id) 
  { 
    children_mirrored_bitmask[axis] ^= (1u << child_id); 
  }
  
  // Outside Mask (tracks whether child nodes are outside the bounding volume)
  constexpr bool is_child_outside(uint8_t child_id) const 
  { 
    return (outside_mask & (1u << child_id)) != 0u; 
  }

  constexpr void set_child_outside(uint8_t child_id) 
  { 
    outside_mask |= (1u << child_id); 
  }
  
  // Returns true if no children are outside
  constexpr bool is_inside() 
  { 
    return outside_mask == 0u; 
  }
  
  // Get the full outside mask
  constexpr uint8_t get_outside_mask() const 
  { 
    return outside_mask; 
  }



/*

// Mirror function
    octree_node_t mirror(bool mx, bool my, bool mz, bool apply_to_children = true) const {
        static constexpr std::array<uint8_t, 8> mirror_x = { NXPYPZ, NXNYPZ, NXPYNZ, NXNYNZ, PXPYPZ, PXNYPZ, PXPYNZ, PXNYNZ };
        static constexpr std::array<uint8_t, 8> mirror_y = { PXNYPZ, PXNYNZ, PXPYPZ, PXPYNZ, NXNYPZ, NXNYNZ, NXPYPZ, NXPYNZ };
        static constexpr std::array<uint8_t, 8> mirror_z = { PXPYNZ, PXPYPZ, PXNYNZ, PXNYPZ, NXPYNZ, NXPYPZ, NXNYNZ, NXNYPZ };

        octree_node_t node2{};
        node2.children_bitmask = 0;

        // Remap children
        for (uint8_t i = 0; i < 8; ++i) {
            if (!has_child(i)) continue;

            uint8_t idx = i;
            if (mx) idx = mirror_x[idx];
            if (my) idx = mirror_y[idx];
            if (mz) idx = mirror_z[idx];

            node2.set_child_bit(idx);
            node2.children[idx] = children[i];
        }

        // Mirror YUV
        node2.yuv[0] = yuv[0];         // Luma
        node2.yuv[1] = mx ? -yuv[1] : yuv[1]; // U
        node2.yuv[2] = my ? -yuv[2] : yuv[2]; // V

        // Mirror child flags
        if (apply_to_children) {
            for (uint8_t i = 0; i < 8; ++i) {
                if (!has_child_ptr(i)) continue;
                if (mx) node2.toggle_child_mirrored(0, i);
                if (my) node2.toggle_child_mirrored(1, i);
                if (mz) node2.toggle_child_mirrored(2, i);
            }
        }

        return node2;
    }

    // Lexicographical compare for canonicalization
    bool less_than(const octree_node_t& other) const {
        for (uint8_t i = 0; i < 8; ++i) {
            if (children[i] != other.children[i])
                return children[i] < other.children[i];
        }
        return children_bitmask < other.children_bitmask;
    }

    octree_node_t get_canonical(bool &mx, bool &my, bool &mz) const {
        octree_node_t nc = *this;
        mx = my = mz = false;

        const std::array<std::tuple<bool,bool,bool>,8> mirrors = {{
            {true,false,false}, {false,true,false}, {false,false,true},
            {true,true,false}, {true,false,true}, {false,true,true},
            {true,true,true}, {false,false,false}
        }};

        for (auto [x,y,z] : mirrors) {
            octree_node_t tmp = mirror(x,y,z);
            if (tmp.less_than(nc)) {
                nc = tmp;
                mx = x; my = y; mz = z;
            }
        }
        return nc;
    }
*/

/*
  octree_node_t mirror(bool x, bool y, bool z, bool apply_to_children = true) const 
  {
    static constexpr std::array<uint8_t, 8> mirror_x = { PXPYPZ, PXPYNZ, PXNYPZ, PXNYNZ, NXPYPZ, NXPYNZ, NXNYPZ, NXNYNZ };
    static constexpr std::array<uint8_t, 8> mirror_y = { PXPYPZ, PXNYPZ, PXPYNZ, PXNYNZ, NXPYPZ, NXNYPZ, NXPYNZ, NXNYNZ };
    static constexpr std::array<uint8_t, 8> mirror_z = { PXPYPZ, PXPYNZ, PXNYPZ, PXNYNZ, NXPYPZ, NXPYNZ, NXNYPZ, NXNYNZ };

    octree_node_t node = *this;
    octree_node_t node2;

    for (uint8_t i = 0; i < 8; ++i) 
    {
      int idx = i;
      if (x) idx = mirror_x[idx];
      if (y) idx = mirror_y[idx];
      if (z) idx = mirror_z[idx];

      if (node.has_child(i)) {
        node2.set_child_bit(idx);
        node2.children[idx] = node.children[i];
      }
    }

    // **Mirror the YUV chroma channels**
    node2.yuv[0] = node.yuv[0]; // Luminance stays the same

    if (x) node2.yuv[1] = -node.yuv[1]; // U channel negated if mirroring along X
    else node2.yuv[1] = node.yuv[1];

    if (y) node2.yuv[2] = -node.yuv[2]; // V channel negated if mirroring along Y
    else node2.yuv[2] = node.yuv[2];

    if (apply_to_children) 
    {
      for (uint8_t i = 0; i < 8; ++i) {
        if (node.has_child_ptr(i)) {
          if (x) node2.toggle_child_mirrored(0, i);
          if (y) node2.toggle_child_mirrored(1, i);
          if (z) node2.toggle_child_mirrored(2, i);
        }
      }
    }

    return node2;
  }
*/
  /*
  octree_node_t get_canonical(bool &x, bool &y, bool &z) const 
  {
    octree_node_t best = *this;
    octree_node_t tmp;
    bool bx = false, by = false, bz = false;
    for (uint8_t i = 0u; i < 8u; ++i) 
    {
      bool mx = (i & 1u) != 0u;
      bool my = (i & 2u) != 0u;
      bool mz = (i & 4u) != 0u;
      tmp = mirror(mx, my, mz);
      if (tmp.children_bitmask < best.children_bitmask) 
      {
        best = tmp;
        bx = mx;
        by = my;
        bz = mz;
      }
    }
    x = bx;
    y = by;
    z = bz;
    return best;
  }
    */
};

#endif // OCTREE_NODE_HPP