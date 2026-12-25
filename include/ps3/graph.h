#ifndef PS3_GRAPH_H
#define PS3_GRAPH_H

#include <cstddef>
#include <span>
#include <vector>

#include "ps3/types.h"

namespace ps3 {

// 允许自环、重边和孤立点。顶点编号为 [0, n)，边编号为 [0, m)。
// 编号越界抛出 std::out_of_range，图类型或参数不符抛出 std::invalid_argument。
class Graph {
public:
    // 创建含 n 个顶点、0 条边的图，允许 n = 0。方向和赋权模式在构造时确定。
    explicit Graph(int n,
                   Direction direction = Direction::Undirected,
                   WeightMode mode = WeightMode::Unweighted);

    bool is_directed() const;
    bool is_weighted() const;
    int vertex_count() const;
    int edge_count() const;

    // 返回新编号，已有编号保持有效。数量超出 int 范围时抛出 std::overflow_error。
    VertexId add_vertex();
    EdgeId add_edge(VertexId u, VertexId v);            // 仅限无权图。
    EdgeId add_edge(VertexId u, VertexId v, Weight w);  // 仅限赋权图，允许零权和负权。

    // 下列引用和 span 借用图的存储，修改图后须重新获取。
    const Edge& edge(EdgeId id) const;
    std::span<const Edge> edges() const;

    // 按加边顺序遍历。无向自环在同一表中占两项，有向图返回出邻接表。
    std::span<const AdjEntry> adj(VertexId u) const;
    // 无向图取邻接项数，有向图取出度与入度之和。
    std::size_t degree(VertexId u) const;

    // 以下接口仅限有向图。自环在出表、入表中各占一项。
    std::span<const AdjEntry> out_adj(VertexId u) const;
    std::span<const AdjEntry> in_adj(VertexId u) const;
    std::size_t out_degree(VertexId u) const;
    std::size_t in_degree(VertexId u) const;

private:
    void check_vertex(VertexId u) const;
    void require_directed() const;
    EdgeId insert_edge(VertexId u, VertexId v, Weight w);

    Direction direction_;
    WeightMode mode_;
    std::vector<Edge> edges_;                     // 每条边只存一份，下标即边编号。
    std::vector<std::vector<AdjEntry>> adj_;      // 每个顶点一张表，有向图中为出表。
    std::vector<std::vector<AdjEntry>> in_adj_;   // 无向图中为空。
};

}  // namespace ps3

#endif  // PS3_GRAPH_H
