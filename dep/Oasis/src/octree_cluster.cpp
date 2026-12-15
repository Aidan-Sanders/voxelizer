
#include "oasis/octree_cluster.hpp"

#include <compare>
#include <unordered_map>
#include <fstream>
#include <sstream>
#include <thread>
#include <iostream>
#include <filesystem>
#include <format>
#include <algorithm>
#include <stack>
#include <set>


#include <cassert>
#include <unordered_map>
#include <fstream>
#include <sstream>
#include <thread>
#include <iostream>
#include <filesystem>
#include <format>
#include <algorithm>
#include <math.h>

void cluster::get_cluster_edges(
  const std::vector<edge_t>& subgraph,
  const std::vector<uint32_t>& cluster,
  std::vector<edge_t>& cluster_edges)
{
  for (const auto& e : subgraph) {
    if (std::binary_search(cluster.begin(), cluster.end(), e.source_id) &&
        std::binary_search(cluster.begin(), cluster.end(), e.target_id)) {
      cluster_edges.push_back(e);
    }
  }
}

std::vector<std::vector<uint32_t>> cluster::cluster_subgraphs(
  const std::vector<edge_t>& edges,
  float inflation,
  int id)
{
  std::cout << "Splitting " << edges.size() << " edges into subgraphs...\n";
  const auto subgraphs = find_subgraphs(edges);
  return batch_clustering(subgraphs, inflation, id);
}

void cluster::set_cluster_center_to_beginning(
  const std::vector<edge_t>& edges,
  std::vector<uint32_t>& cluster)
{
  if (cluster.size() <= 1) return;

  std::unordered_map<uint32_t, float> weights;
  for (const auto& [src, tgt, w] : edges) {
    weights[src] += w;
    weights[tgt] += w;
  }

  const auto max_it = std::max_element(cluster.begin(), cluster.end(), [&](uint32_t a, uint32_t b) {
    return weights[a] < weights[b];
  });

  if (max_it != cluster.begin()) {
    std::iter_swap(cluster.begin(), max_it);
  }
}

void cluster::write_edges_to_file(
  const std::vector<edge_t>& edges,
  std::string_view filename)
{
  std::ofstream out{std::string(filename)};
  for (const auto& [src, tgt, w] : edges)
    out << src << ' ' << tgt << ' ' << w << '\n';
}

std::vector<std::vector<uint32_t>> cluster::mcl(
  const std::vector<edge_t>& edges,
  float inflation,
  int id)
{
  if (edges.empty()) return {};

  const std::string fn_in = std::format("edges{}.txt", id);
  const std::string fn_out = std::format("clusters{}.txt", id);
  const unsigned threads = std::max(1u, std::thread::hardware_concurrency());

  write_edges_to_file(edges, fn_in);

  const std::string cmd = std::format(
    "{}/local/bin/mcl {} --abc -I {} -q x -V all -te {} -o {}",
    getenv("HOME"), fn_in, inflation, threads, fn_out
  );

  if (int res = std::system(cmd.c_str()); res != 0) {
    std::cerr << "Error: MCL execution failed with code " << res << '\n';
    std::exit(res);
  }

  std::ifstream in(fn_out);
  std::string line;
  std::vector<std::vector<uint32_t>> clusters;

  while (std::getline(in, line)) {
    std::stringstream ss(line);
    std::string token;
    std::vector<uint32_t> cluster;

    while (std::getline(ss, token, '\t')) {
      cluster.push_back(std::stoul(token));
    }

    std::sort(cluster.begin(), cluster.end());
    clusters.push_back(std::move(cluster));
  }

  std::filesystem::remove(fn_in);
  std::filesystem::remove(fn_out);

  return clusters;
}

std::vector<std::vector<cluster::edge_t>> cluster::find_subgraphs(const std::vector<edge_t>& edges) 
{
  std::unordered_map<uint32_t, std::vector<edge_t>> adj;
  std::vector<std::vector<edge_t>> subgraphs;

  for (const auto& e : edges) {
    adj[e.source_id].push_back(e);
    adj[e.target_id].push_back(e);
  }

  std::stack<uint32_t> stack;

  while (!adj.empty()) {
    uint32_t root = adj.begin()->first;
    std::set<edge_t> visited(std::make_move_iterator(adj[root].begin()), std::make_move_iterator(adj[root].end()));
    adj.erase(root);

    for (const auto& e : visited) {
      stack.push(e.source_id == root ? e.target_id : e.source_id);
    }

    while (!stack.empty()) {
      uint32_t node = stack.top();
      stack.pop();

      auto it = adj.find(node);
      if (it == adj.end()) continue;

      for (const auto& e : it->second) {
        visited.insert(e);
        stack.push(e.source_id == node ? e.target_id : e.source_id);
      }

      adj.erase(it);
    }

    subgraphs.emplace_back(visited.begin(), visited.end());
  }

  return subgraphs;
}

std::vector<std::vector<uint32_t>> cluster::batch_clustering(
  const std::vector<std::vector<edge_t>>& subgraphs,
  float inflation,
  int id)
{
  constexpr size_t max_batch = 50000;
  std::vector<edge_t> batch;
  batch.reserve(max_batch);

  std::vector<std::vector<uint32_t>> clusters;
  std::vector<edge_t> temp_edges;
  const size_t log_step = std::max(subgraphs.size() / 10, size_t(1));

  std::cout << "Found " << subgraphs.size() << " subgraphs. ";

  size_t i = 0;
  for (const auto& sg : subgraphs) {
    if ((i++ % log_step) == 0) {
      std::cout << std::round(100.0 * i / subgraphs.size()) << "%.." << std::flush;
    }

    if (sg.size() > max_batch) {
      auto sub_clusters = mcl(sg, inflation, id);
      for (auto& c : sub_clusters) {
        temp_edges.clear();
        get_cluster_edges(sg, c, temp_edges);
        set_cluster_center_to_beginning(temp_edges, c);
      }
      clusters.insert(clusters.end(), sub_clusters.begin(), sub_clusters.end());
    }
    else if (batch.size() + sg.size() < max_batch) {
      batch.insert(batch.end(), sg.begin(), sg.end());
    }
    else {
      auto sub_clusters = mcl(batch, inflation, id);
      for (auto& c : sub_clusters) {
        temp_edges.clear();
        get_cluster_edges(batch, c, temp_edges);
        set_cluster_center_to_beginning(temp_edges, c);
      }
      clusters.insert(clusters.end(), sub_clusters.begin(), sub_clusters.end());

      batch = sg;
    }
  }

  if (!batch.empty()) {
    auto sub_clusters = mcl(batch, inflation, id);
    for (auto& c : sub_clusters) {
      temp_edges.clear();
      get_cluster_edges(batch, c, temp_edges);
      set_cluster_center_to_beginning(temp_edges, c);
    }
    clusters.insert(clusters.end(), sub_clusters.begin(), sub_clusters.end());
  }

  print_histogram(subgraphs, clusters);
  return clusters;
}

void cluster::print_histogram(
  const std::vector<std::vector<edge_t>>& subgraphs,
  const std::vector<std::vector<uint32_t>>& clusters)
{
  constexpr size_t bins = 16;
  constexpr size_t bin_size = 5;

  auto compute_hist = [&](const auto& data) {
    std::vector<size_t> hist(bins, 0);
    for (const auto& g : data) {
      size_t idx = std::min(g.size() / bin_size, bins - 1);
      hist[idx]++;
    }
    return hist;
  };

  std::cout << "\n# Histogram of Subgraph and Cluster Sizes\n# Nodes";
  for (size_t i = 1; i < bins; ++i) 
    std::cout << ", " << i * bin_size;
  std::cout << "\n";

  // Helper to print histogram for given data and label
  auto print_hist = [&](const char* label, const auto& data) {
    std::cout << label;
    auto hist = compute_hist(data);
    for (size_t i = 1; i < bins; ++i)
      std::cout << ", " << hist[i];
    std::cout << '\n';
  };

  print_hist("Subgraphs", subgraphs);
  print_hist("Clusters", clusters);
}

void cluster::test_subgraph() {
  const std::vector<edge_t> edges = {
    {0, 1, 1.0f}, {1, 2, 1.0f}, {0, 2, 1.0f}, {2, 3, 1.0f}
  };

  auto subgraphs = find_subgraphs(edges);
  std::cout << "Subgraphs found: " << subgraphs.size() << '\n';
  assert(subgraphs.size() == 1);
}

void cluster::test_subgraph2(std::string_view edge_file) {
  std::ifstream file{std::string(edge_file)};
  std::string line;
  std::vector<edge_t> edges;

  while (std::getline(file, line)) {
    std::stringstream ss(line);
    edge_t e;
    ss >> e.source_id >> e.target_id;
    e.weight = 1.0f;
    edges.push_back(e);
  }

  auto subgraphs = find_subgraphs(edges);
  std::cout << "Found " << subgraphs.size() << " subgraphs from " << edges.size() << " edges\n";

  std::vector<size_t> hist(16, 0);
  constexpr size_t bin = 10;
  size_t total = 0;

  for (const auto& g : subgraphs) {
    total += g.size();
    hist[std::min(g.size() / bin, hist.size() - 1)]++;
  }

  std::cout << "Total edges in subgraphs: " << total << '\n';
  std::cout << "Histogram:\n";

  for (size_t i = 1; i < hist.size(); ++i) std::cout << i * bin << ", ";
  std::cout << '\n';

  for (auto h : hist) std::cout << h << ", ";
  std::cout << '\n';
}