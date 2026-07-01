/*
Copyright 2026 The DagFrame Authors

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/

#include "core/graph.h"

namespace dag_frame {

// ============================================================================
// SubGraph Implementation
// ============================================================================

void SubGraph::Clear() {
  for (auto&& it : node_wrappers_) {
    it.second.Clear();
  }
}
void SubGraph::AddEdge(const std::string& pre_node_name, size_t out_index,
                       const std::string& next_node_name, size_t in_index) {
  // Create or get node wrappers for both nodes.
  NodeWrapper* pre_node = CreateNodeWrapper(pre_node_name);
  NodeWrapper* next_node = CreateNodeWrapper(next_node_name);
  // Create the edge and add it to the edge list.
  edges_.emplace(edges_.end(), pre_node, out_index, next_node, in_index);
  Edge& edge = edges_.back();
  // Add the edge to both nodes' edge lists.
  pre_node->out_edges_.push_back(&edge);
  next_node->in_edges_.push_back(&edge);
}

NodeWrapper* SubGraph::CreateNodeWrapper(const std::string& name) {
  NodeWrapper* node_wrapper = nullptr;
  auto it = node_wrappers_.find(name);
  if (it == node_wrappers_.end()) {
    // Create new wrapper if it doesn't exist.
    node_wrapper = &node_wrappers_[name];
    node_wrapper->node_ = (*graph_option_->nodes_).at(name);
  } else {
    // Return existing wrapper.
    node_wrapper = &it->second;
  }
  return node_wrapper;
}

bool SubGraph::Build() {
  // Determine if async execution is enabled.
  async_execute_graph_ = graph_option_->thread_pool_ && graph_option_->async_execute_graph_;
  for (auto&& it : node_wrappers_) {
    NodeWrapper* n_w = &it.second;
    // Associate node context with the wrapper.
    n_w->node_context_ = &node_contexts_->at(n_w->node_->Name());
    // Identify end nodes (nodes with no outgoing edges).
    if (n_w->IsEnd()) {
      end_nodes_.push_back(n_w);
    }
  }
  return CheckGraph();
}

bool SubGraph::HasCycle() const {
  // DFS-based cycle detection using three-state coloring.
  // 0 = unvisited, 1 = in-progress (on current DFS stack), 2 = done.
  std::unordered_map<std::string, int> state;
  for (auto&& it : node_wrappers_) {
    state[it.first] = 0;
  }
  // Recursive DFS helper.
  std::function<bool(const std::string&)> dfs = [&](const std::string& name) -> bool {
    state[name] = 1;  // Mark as in-progress.
    auto it = node_wrappers_.find(name);
    if (it != node_wrappers_.end()) {
      for (auto&& edge : it->second.out_edges_) {
        const std::string& next_name = edge->dst_->node_->Name();
        if (state[next_name] == 1) {
          // Found a back edge → cycle detected.
          return true;
        }
        if (state[next_name] == 0) {
          if (dfs(next_name))
            return true;
        }
      }
    }
    state[name] = 2;  // Mark as done.
    return false;
  };
  // Start DFS from all nodes (handles disconnected components).
  for (auto&& it : node_wrappers_) {
    if (state[it.first] == 0) {
      if (dfs(it.first))
        return true;
    }
  }
  return false;
}

void SubGraph::Destroy() {
  Clear();
  edges_.clear();
  node_wrappers_.clear();
}

void SubGraph::AddStartNode(const std::string& node_name) {
  start_nodes_.push_back(CreateNodeWrapper(node_name));
}
void SubGraph::TraverseEdges(NodeWrapper* cur_node, std::vector<NodeWrapper*>* next_nodes) {
  if (cur_node->IsEnd()) {
    if (++graph_context_->end_node_counter_ == end_nodes_.size() &&
        graph_context_->post_executor_) {
      graph_context_->post_executor_();
    }
    return;
  }
  // Collect sync child nodes to execute inline after the edge loop.
  // This avoids thread pool overhead for synchronous nodes.
  std::vector<NodeWrapper*> sync_ready_nodes;

  for (auto&& edge : cur_node->out_edges_) {
    // Transfer output data from parent to child node.
    edge->dst_->node_context_->input_vec_[edge->input_index_] =
        cur_node->node_context_->output_vec_[edge->output_index_];
    // Check if all parent nodes have called this node.
    if (!edge->dst_->Call())
      continue;
    // Check if node context is valid (has all required inputs).
    if (!edge->dst_->CheckContext()) {
      VLOG(1) << "Required input missing, skip node: " << edge->dst_->node_->Name();
      // Skip node if missing required inputs.
      next_nodes->push_back(edge->dst_);
      continue;
    }
    if (async_execute_graph_) [[likely]] {
      // Async execution mode.
      if (edge->dst_->node_->IsNodeType(NodeType::kAsync)) {
        // Execute async/partition nodes in thread pool.
        AsyncExecuteCurNode(edge->dst_);
      } else {
        // Collect sync child nodes for inline execution to avoid thread switch.
        sync_ready_nodes.push_back(edge->dst_);
        next_nodes->push_back(edge->dst_);
      }
    } else {
      // Sync execution mode: execute child node immediately.
      edge->dst_->Execute(nullptr);
      next_nodes->push_back(edge->dst_);
    }
  }

  // Execute all collected sync child nodes inline on the current thread.
  for (auto* node : sync_ready_nodes) {
    node->Execute(nullptr);
  }
}

void SubGraph::ExecuteNextNode(NodeWrapper* cur_node) {
  std::vector<NodeWrapper*> cur_nodes;
  cur_nodes.push_back(cur_node);
  do {
    std::vector<NodeWrapper*> next_nodes;
    for (auto* node : cur_nodes) {
      TraverseEdges(node, &next_nodes);
    }
    cur_nodes.swap(next_nodes);
  } while (!cur_nodes.empty());
}

void SubGraph::Execute() {
  if (async_execute_graph_) [[likely]] {
    // Async mode: submit all start nodes to thread pool.
    for (auto&& start_node : start_nodes_) {
      AsyncExecuteCurNode(start_node);
    }
  } else {
    // Sync mode: execute all start nodes first, then do a unified BFS
    // traversal. This ensures independent start nodes are processed together
    // rather than each one traversing its entire subgraph sequentially.
    std::vector<NodeWrapper*> cur_nodes;
    for (auto&& start_node : start_nodes_) {
      start_node->Execute(nullptr);
      cur_nodes.push_back(start_node);
    }
    do {
      std::vector<NodeWrapper*> next_nodes;
      for (auto* node : cur_nodes) {
        TraverseEdges(node, &next_nodes);
      }
      cur_nodes.swap(next_nodes);
    } while (!cur_nodes.empty());
  }
}

void SubGraph::PrintDebugInfo() const {
  std::ostringstream ss;
  if (!graph_context_->UniqueId().empty()) {
    ss << "UniqueId=" << graph_context_->UniqueId() << ";";
  }
  ss << "NodeTimeCost:";
  for (auto&& it : *node_contexts_) {
    ss << it.first << "=" << it.second.NodeTimeCost() / 1000.0 << ",";
  }
  LOG(ERROR) << ss.str();
}

// ============================================================================
// Graph Implementation
// ============================================================================

void Graph::Clear() {
  for (auto&& s_g : sub_graphs_) {
    s_g.Clear();
  }
  graph_context_.Clear();
}

bool Graph::Build(const GraphOption& option) {
  graph_option_ = &option;
  // Validate configuration.
  if (graph_option_->sub_graph_config_.empty())
    return false;
  if (graph_option_->nodes_->empty())
    return false;
  // Clear and initialize node contexts.
  node_contexts_.clear();
  for (auto&& it : *graph_option_->nodes_) {
    const Node* node = it.second;
    // Create node context and initialize the node.
    auto& node_context =
        node_contexts_.emplace(node->Name(), NodeContext(node->Option(), &graph_context_))
            .first->second;
    node->InitOnStartup(&node_context);
  }
  // Resize sub-graphs vector to accommodate all sub-graphs.
  sub_graphs_.resize(graph_option_->sub_graph_config_.rbegin()->first + 1);
  // Build each sub-graph.
  for (auto&& it : graph_option_->sub_graph_config_) {
    size_t sub_id = it.first;
    auto& configs = it.second;
    SubGraph& s_g = sub_graphs_[sub_id];
    // Configure sub-graph.
    s_g.graph_option_ = graph_option_;
    s_g.graph_context_ = &graph_context_;
    s_g.node_contexts_ = &node_contexts_;
    // Process edge configurations.
    for (auto&& config : configs) {
      if (std::get<0>(config).empty()) {
        // Add start node.
        s_g.AddStartNode(std::get<2>(config));
      } else {
        // Add edge between nodes.
        s_g.AddEdge(std::get<0>(config), std::get<1>(config), std::get<2>(config),
                    std::get<3>(config));
      }
    }
    // Build sub-graph.
    if (!s_g.Build()) {
      return false;
    }
  }
  return true;
}

void Graph::Destroy() {
  std::for_each(sub_graphs_.begin(), sub_graphs_.end(),
                [](SubGraph& s_g) { s_g.Destroy(); });  // NOLINT
  sub_graphs_.clear();
  node_contexts_.clear();
  graph_option_ = nullptr;
}

void Graph::PrintDebugInfo() const {
  if (!graph_context_.IsDebug())
    return;
  sub_graphs_[graph_context_.sub_graph_index_].PrintDebugInfo();
}

}  // namespace dag_frame
