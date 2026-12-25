#include "ps3/graph.h"

#include <limits>
#include <stdexcept>

namespace ps3 {

Graph::Graph(int n, Direction direction, WeightMode mode)
    : direction_(direction), mode_(mode) {
    if (n < 0) {
        throw std::invalid_argument("顶点数不能为负");
    }
    if (direction != Direction::Undirected && direction != Direction::Directed) {
        throw std::invalid_argument("无效的图方向");
    }
    if (mode != WeightMode::Unweighted && mode != WeightMode::Weighted) {
        throw std::invalid_argument("无效的赋权模式");
    }
    adj_.resize(n);
    if (is_directed()) {
        in_adj_.resize(n);
    }
}

bool Graph::is_directed() const {
    return direction_ == Direction::Directed;
}

bool Graph::is_weighted() const {
    return mode_ == WeightMode::Weighted;
}

int Graph::vertex_count() const {
    return static_cast<int>(adj_.size());
}

int Graph::edge_count() const {
    return static_cast<int>(edges_.size());
}

void Graph::check_vertex(VertexId u) const {
    if (u < 0 || u >= vertex_count()) {
        throw std::out_of_range("顶点编号越界");
    }
}

void Graph::require_directed() const {
    if (!is_directed()) {
        throw std::invalid_argument("此操作仅适用于有向图");
    }
}

VertexId Graph::add_vertex() {
    const VertexId id = vertex_count();
    if (id == std::numeric_limits<int>::max()) {
        throw std::overflow_error("顶点数超出 int 范围");
    }
    adj_.emplace_back();
    if (is_directed()) {
        try {
            in_adj_.emplace_back();
        } catch (...) {
            adj_.pop_back();
            throw;
        }
    }
    return id;
}

EdgeId Graph::add_edge(VertexId u, VertexId v) {
    if (is_weighted()) {
        throw std::invalid_argument("赋权图必须指定权值");
    }
    return insert_edge(u, v, 1);
}

EdgeId Graph::add_edge(VertexId u, VertexId v, Weight w) {
    if (!is_weighted()) {
        throw std::invalid_argument("无权图不能指定权值");
    }
    return insert_edge(u, v, w);
}

EdgeId Graph::insert_edge(VertexId u, VertexId v, Weight w) {
    check_vertex(u);
    check_vertex(v);
    const EdgeId id = edge_count();
    if (id == std::numeric_limits<int>::max()) {
        throw std::overflow_error("边数超出 int 范围");
    }

    // 无向自环的两项写入同一张表。分配失败时撤销已经写入的记录。
    auto& first = adj_[u];
    auto& second = is_directed() ? in_adj_[v] : adj_[v];
    const auto old_size = first.size();
    edges_.push_back({u, v, w});
    try {
        first.push_back({v, id});
        second.push_back({u, id});
    } catch (...) {
        if (first.size() != old_size) {
            first.pop_back();
        }
        edges_.pop_back();
        throw;
    }
    return id;
}

const Edge& Graph::edge(EdgeId id) const {
    if (id < 0 || id >= edge_count()) {
        throw std::out_of_range("边编号越界");
    }
    return edges_[id];
}

std::span<const Edge> Graph::edges() const {
    return edges_;
}

std::span<const AdjEntry> Graph::adj(VertexId u) const {
    check_vertex(u);
    return adj_[u];
}

std::span<const AdjEntry> Graph::out_adj(VertexId u) const {
    require_directed();
    return adj(u);
}

std::span<const AdjEntry> Graph::in_adj(VertexId u) const {
    require_directed();
    check_vertex(u);
    return in_adj_[u];
}

std::size_t Graph::degree(VertexId u) const {
    return adj(u).size() + (is_directed() ? in_adj(u).size() : 0);
}

std::size_t Graph::out_degree(VertexId u) const {
    return out_adj(u).size();
}

std::size_t Graph::in_degree(VertexId u) const {
    return in_adj(u).size();
}

}  // namespace ps3
