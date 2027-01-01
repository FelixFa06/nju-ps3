#include "ps3/connectivity.h"
#include "cuts.h"
#include "../core/validation.h"

#include <algorithm>

namespace ps3 {

CutResult detail::find_cuts(const Graph& g, const std::vector<bool>& removed) {
    require_undirected(g);
    const int n = g.vertex_count();
    std::vector<int> dfn(n), low(n), parent(n, INVALID_VERTEX), parent_edge(n, INVALID_EDGE);
    std::vector<std::size_t> next(n);
    std::vector<bool> cut(n);
    CutResult result;
    int time = 0;

    for (int root = 0; root < n; ++root) {
        if (dfn[root]) continue;
        int children = 0;
        int u = root;
        dfn[u] = low[u] = ++time;
        while (true) {
            const auto adj = g.adj(u);
            if (next[u] == adj.size()) {
                if (u == root) break;
                // 子树扫描完毕，沿父边回溯。等号能判割点，不能判割边。
                const int p = parent[u];
                low[p] = std::min(low[p], low[u]);
                if (p != root && low[u] >= dfn[p]) cut[p] = true;
                if (low[u] > dfn[p]) result.cut_edges.push_back(parent_edge[u]);
                u = p;
                continue;
            }
            const auto [v, id] = adj[next[u]++];
            // 只跳过父边，另一条通向父顶点的平行边仍是后向边。
            if (id == parent_edge[u] || (!removed.empty() && removed[id])) continue;
            if (dfn[v]) {
                low[u] = std::min(low[u], dfn[v]);
            } else {
                if (u == root) ++children;
                parent[v] = u;
                parent_edge[v] = id;
                dfn[v] = low[v] = ++time;
                u = v;
            }
        }
        cut[root] = children >= 2;
    }
    for (int u = 0; u < n; ++u) {
        if (cut[u]) result.cut_vertices.push_back(u);
    }
    return result;
}

CutResult dfscv(const Graph& g) {
    return detail::find_cuts(g, {});
}

}  // namespace ps3
