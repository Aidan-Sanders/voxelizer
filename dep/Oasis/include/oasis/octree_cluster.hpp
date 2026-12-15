//
// Copyright (c) 2025 REFUGE STUDIOS PTY LTD. All rights reserved.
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
// Originally created by remi on 19-09-19.
// Continued by REFUGE STUDIOS PLY LTD
//
#pragma once
#ifndef OCTREE_CLUSTER_HPP
#define OCTREE_CLUSTER_HPP 

#include <vector>
#include <string_view>
#include <cstdint>

class cluster {
public:
  struct edge_t {
    uint32_t source_id;
    uint32_t target_id;
    float weight;

    auto operator<=>(const edge_t&) const = default;
  };

  static std::vector<std::vector<uint32_t>> cluster_subgraphs(
    const std::vector<edge_t>& edges,
    float inflation,
    int id = 0
  );

  static std::vector<std::vector<edge_t>> find_subgraphs(const std::vector<edge_t>& edges);

  static std::vector<std::vector<uint32_t>> batch_clustering(
    const std::vector<std::vector<edge_t>>& subgraphs,
    float inflation,
    int id = 0
  );

  static std::vector<std::vector<uint32_t>> mcl(
    const std::vector<edge_t>& edges,
    float inflation,
    int id = 0
  );

  static void get_cluster_edges(
    const std::vector<edge_t>& subgraph,
    const std::vector<uint32_t>& cluster,
    std::vector<edge_t>& cluster_edges
  );

  static void set_cluster_center_to_beginning(
    const std::vector<edge_t>& edges,
    std::vector<uint32_t>& cluster
  );

  static void write_edges_to_file(
    const std::vector<edge_t>& edges,
    std::string_view filename
  );

  static void print_histogram(
    const std::vector<std::vector<edge_t>>& subgraphs,
    const std::vector<std::vector<uint32_t>>& clusters
  );

  static void test_subgraph();
  static void test_subgraph2(std::string_view edge_file);
};

#endif // OCTREE_CLUSTER_HPP