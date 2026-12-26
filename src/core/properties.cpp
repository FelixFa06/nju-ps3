#include "ps3/properties.h"

#include <utility>
#include <vector>

namespace ps3 {

bool has_self_loop(const Graph& graph) {
    for (const auto& edge : graph.edges()) {
        if (edge.u == edge.v) return true;
    }
    return false;
}

bool has_parallel_edges(const Graph& graph) {
    // last[v] 记录上一次从哪个顶点、沿哪条边访问 v。
    std::vector<std::pair<VertexId, EdgeId>> last(graph.vertex_count(), {INVALID_VERTEX, INVALID_EDGE});
    for (VertexId u = 0; u < graph.vertex_count(); ++u) {
        for (auto [v, id] : graph.adj(u)) {
            const auto [from, prev] = last[v];
            // 同一条无向自环的两个邻接项共用边号。
            if (from == u && prev != id) return true;
            last[v] = {u, id};
        }
    }
    return false;
}

bool is_simple(const Graph& graph) {
    return !has_self_loop(graph) && !has_parallel_edges(graph);
}

}  // namespace ps3
