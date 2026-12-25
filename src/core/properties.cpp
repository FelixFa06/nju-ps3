#include "ps3/properties.h"

#include <vector>

namespace ps3 {

bool has_self_loop(const Graph& graph) {
    for (const auto& edge : graph.edges()) {
        if (edge.u == edge.v) {
            return true;
        }
    }
    return false;
}

bool has_parallel_edges(const Graph& graph) {
    // 用当前顶点 u 标记本轮已访问的邻点，避免每轮清空整个数组。
    struct Visit {
        VertexId from = INVALID_VERTEX;
        EdgeId id = INVALID_EDGE;
    };
    std::vector<Visit> last(graph.vertex_count());
    for (VertexId u = 0; u < graph.vertex_count(); ++u) {
        for (const auto& [v, id] : graph.adj(u)) {
            // 同一条无向自环有两个邻接项，只有不同边号才算重边。
            if (last[v].from == u && last[v].id != id) {
                return true;
            }
            last[v] = {u, id};
        }
    }
    return false;
}

bool is_simple(const Graph& graph) {
    return !has_self_loop(graph) && !has_parallel_edges(graph);
}

}  // namespace ps3
