#include "ps3/connectivity.h"
#include "../core/validation.h"

#include <algorithm>

namespace ps3 {

std::optional<Graph> strong_orientation(const Graph& g) {
    detail::require_undirected(g);
    const int n = g.vertex_count();
    if (n == 0) return std::nullopt;
    std::vector<int> dfn(n), low(n), parent(n, INVALID_VERTEX), tail(g.edge_count(), INVALID_VERTEX);
    std::vector<std::size_t> next(n);
    int u = 0, time = 1;
    dfn[u] = low[u] = time;
    while (true) {
        const auto adj = g.adj(u);
        if (next[u] == adj.size()) {
            if (u == 0) break;
            const int p = parent[u];
            if (low[u] > dfn[p]) return std::nullopt;  // 父边是割边。
            low[p] = std::min(low[p], low[u]);
            u = p;
            continue;
        }
        const auto [v, id] = adj[next[u]++];
        if (tail[id] != INVALID_VERTEX) continue;
        // 首次扫描时，树边从父到子，后向边从后代到祖先。平行边独立定向。
        tail[id] = u;
        if (!dfn[v]) {
            parent[v] = u;
            dfn[v] = low[v] = ++time;
            u = v;
        } else {
            low[u] = std::min(low[u], dfn[v]);
        }
    }
    if (time != n) return std::nullopt;
    Graph result(n, Direction::Directed, g.is_weighted() ? WeightMode::Weighted : WeightMode::Unweighted);
    for (EdgeId id = 0; id < g.edge_count(); ++id) {
        const auto& e = g.edge(id);
        const auto head = tail[id] == e.u ? e.v : e.u;
        if (g.is_weighted()) result.add_edge(tail[id], head, e.weight);
        else result.add_edge(tail[id], head);
    }
    return result;
}

}  // namespace ps3
