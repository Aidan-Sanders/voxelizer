# USSVDAG
![windows mingw workflow](https://github.com/refuge-studios/ussvdag/actions/workflows/windows-mingw.yml/badge.svg)
![windows msvc workflow](https://github.com/refuge-studios/ussvdag/actions/workflows/windows-msvc.yml/badge.svg)
![linux workflow](https://github.com/refuge-studios/ussvdag/actions/workflows/linux.yml/badge.svg)

![logo](https://github.com/refuge-studios/ussvdag/blob/main/.github/image.png)

USSVDAG (Symmetry-aware Sparse Voxel Directed Acyclic Graph) is a high-performance voxel compression and rendering data structure inspired by Symmetry-aware Sparse Voxel DAGs (SSVDAGs) by Jaspe Villanueva, Marton, and Gobbetti. It extends traditional Sparse Voxel Octree (SVO) and Sparse Voxel DAG (SVDAG) representations by embedding symmetry information—mirror transformations—directly into each node header. This enables enhanced spatial redundancy elimination, efficient memory usage, and real-time traversal for volumetric rendering applications.

## Overview

USSVDAG is built upon the foundation of Sparse Voxel Octree Directed Acyclic Graphs, with an added layer of symmetry awareness:

- Stores mirroring invariants (X/Y/Z axis reflections) in the header of each node.
- Exploits planar symmetry to deduplicate mirrored subtrees.
- Produces GPU-friendly output buffers optimized for ray traversal.
- Supports fully out-of-core construction and streaming.

By integrating geometric reflection detection directly into the compression pipeline, USSVDAG achieves significantly improved deduplication, especially in scenes with architectural or natural symmetry.

## Getting Started

### Clone the Repository
Clone with submodules:
```
git clone --recursive git@github.com:refuge-studios/ussvdag.git
```
If already cloned without submodules:
```
git submodule init
git submodule update
```

### References

> SSVDAGs: Symmetry-aware Sparse Voxel DAGs
Jaspe Villanueva, Marton, Gobbetti
Journal of Computer Graphics Techniques, 2017
[Paper PDF](https://www.crs4.it/vic/data/papers/jcgt2017-ssvdags.pdf)
[BibTex + Details](https://www.crs4.it/vic/cgi-bin/bib-page.cgi?id=%27Jaspe%3A2017%3ASSV%27)

> Efficient Sparse Voxel Octrees
Laine and Karras, NVIDIA Research
[Link to Paper](https://research.nvidia.com/publication/2010-02_efficient-sparse-voxel-octrees)