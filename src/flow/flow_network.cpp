#include "ps3/flow.h"

#include <stdexcept>
#include <utility>

namespace ps3 {

FlowNetwork::FlowNetwork(int n, VertexId source, VertexId sink)
    : FlowNetwork(Graph(n, Direction::Directed, WeightMode::Weighted), source, sink) {}

FlowNetwork::FlowNetwork(Graph graph, VertexId source, VertexId sink)
    : graph_(std::move(graph)) {
    if (!graph_.is_directed() || !graph_.is_weighted()) {
        throw std::invalid_argument("流网络要求赋权有向图");
    }
    set_terminals(source, sink);
    for (const auto& e : graph_.edges()) {
        if (e.weight < 0) throw std::invalid_argument("容量不能为负");
    }
}

void FlowNetwork::set_terminals(VertexId source, VertexId sink) {
    const int n = graph_.vertex_count();
    if (source < 0 || source >= n || sink < 0 || sink >= n) {
        throw std::out_of_range("源或汇编号越界");
    }
    if (source == sink) throw std::invalid_argument("源和汇必须不同");
    source_ = source;
    sink_ = sink;
}

EdgeId FlowNetwork::add_arc(VertexId u, VertexId v, Capacity capacity) {
    if (capacity < 0) throw std::invalid_argument("容量不能为负");
    return graph_.add_edge(u, v, capacity);
}

std::vector<EdgeId> cut_edges(const Graph& graph, const std::vector<bool>& source_side) {
    if (!graph.is_directed() || source_side.size() != static_cast<std::size_t>(graph.vertex_count())) {
        throw std::invalid_argument("源汇割要求有向图及每个顶点的划分");
    }
    std::vector<EdgeId> ids;
    for (int id = 0; id < graph.edge_count(); ++id) {
        const auto& e = graph.edge(id);
        if (source_side[e.u] && !source_side[e.v]) ids.push_back(id);
    }
    return ids;
}

}  // namespace ps3
