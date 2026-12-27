#include "common.h"

namespace ps3 {

bool detail::bellman_ford_rounds(const Graph& g, Labels& labels) {
    const auto& d = labels.d;
    for (int i = 0; i < g.vertex_count(); ++i) {
        bool changed = false;
        for (EdgeId id = 0; id < g.edge_count(); ++id) {
            const auto [u, v, w] = g.edge(id);
            if (d[u] != INF && labels.relax(v, d[u] + w, u, id)) changed = true;
            if (!g.is_directed() && d[v] != INF && labels.relax(u, d[v] + w, v, id)) changed = true;
        }
        if (!changed) return true;
    }
    // 第 n 轮仍有改进，存在可达负圈。零图供 Johnson 使用。
    return g.vertex_count() == 0;
}

std::optional<ShortestPaths> bellman_ford(const Graph& g, VertexId source) {
    detail::Labels labels(g.vertex_count());
    labels.set_source(source);
    if (!detail::bellman_ford_rounds(g, labels)) return std::nullopt;
    return labels.finish();
}

}  // namespace ps3
