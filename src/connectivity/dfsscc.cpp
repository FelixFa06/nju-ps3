#include "ps3/connectivity.h"

#include <algorithm>
#include <stdexcept>

namespace ps3 {

SCCResult dfsscc(const Graph& g) {
    if (!g.is_directed()) throw std::invalid_argument("强连通分支需要有向图");
    const int n = g.vertex_count();
    SCCResult result;
    result.component.assign(n, -1);
    std::vector<int> dfn(n), low(n), parent(n, INVALID_VERTEX), stack;
    std::vector<std::size_t> next(n);
    int time = 0;
    for (int root = 0; root < n; ++root) {
        if (dfn[root]) continue;
        int u = root;
        while (u != INVALID_VERTEX) {
            if (!dfn[u]) {
                dfn[u] = low[u] = ++time;
                stack.push_back(u);
            }
            const auto adj = g.out_adj(u);
            if (next[u] < adj.size()) {
                const int v = adj[next[u]++].to;
                if (!dfn[v]) {
                    parent[v] = u;
                    u = v;
                } else if (result.component[v] == -1) {
                    // 访问过且还未分配分支号，恰好说明 v 仍在栈中。
                    low[u] = std::min(low[u], dfn[v]);
                }
                continue;
            }
            if (low[u] == dfn[u]) {
                const int id = static_cast<int>(result.components.size());
                auto& group = result.components.emplace_back();
                while (true) {
                    const int v = stack.back();
                    stack.pop_back();
                    result.component[v] = id;
                    group.push_back(v);
                    if (v == u) break;
                }
            }
            const int p = parent[u];
            if (p != INVALID_VERTEX) low[p] = std::min(low[p], low[u]);
            u = p;
        }
    }
    return result;
}

bool is_strongly_connected(const Graph& g) {
    return dfsscc(g).components.size() == 1;
}

}  // namespace ps3
