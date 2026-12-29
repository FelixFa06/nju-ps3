#include "common.h"

namespace ps3 {

std::vector<VertexId> vertex_independent(const Graph& g) {
    detail::require_simple_undirected(g);
    const int n = g.vertex_count();
    std::vector<int> degree(n);
    for (int u = 0; u < n; ++u) degree[u] = static_cast<int>(g.degree(u));

    // CH 8.3：-1 表示已删除。每个点只在删除时更新一次邻点的剩余度数。
    auto remove = [&](int u) {
        if (degree[u] < 0) return;
        degree[u] = -1;
        for (auto [v, id] : g.adj(u)) {
            if (degree[v] >= 0) --degree[v];
        }
    };
    std::vector<VertexId> result;
    while (true) {
        int v = INVALID_VERTEX;
        for (int u = 0; u < n; ++u) {
            if (degree[u] >= 0 && (v == INVALID_VERTEX || degree[u] < degree[v])) v = u;
        }
        if (v == INVALID_VERTEX) break;
        result.push_back(v);
        remove(v);
        for (auto [u, id] : g.adj(v)) remove(u);
    }
    return result;
}

}  // namespace ps3
