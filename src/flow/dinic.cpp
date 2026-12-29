#include "residual_network.h"

#include <algorithm>

namespace ps3 {

MaxFlowResult dinic(const FlowNetwork& network) {
    detail::ResidualNetwork r(network);
    const int n = network.graph().vertex_count();
    std::vector<int> level(n);
    std::vector<std::size_t> parent(n), next(n);
    while (r.bfs(level)) {
        // 同一层次图内共享当前弧。增广新产生的反向弧只会指向上一层。
        std::fill(next.begin(), next.end(), 0);
        int u = r.s;
        while (true) {
            if (u == r.t) {
                r.augment(parent);
                u = r.s;
                continue;
            }
            if (next[u] == r.adj[u].size()) {
                if (u == r.s) break;  // 已得到阻塞流。
                u = r.arcs[parent[u] ^ 1].to;
                ++next[u];
                continue;
            }
            const auto id = r.adj[u][next[u]];
            const auto [v, cap] = r.arcs[id];
            if (!cap || level[v] != level[u] + 1) {
                ++next[u];
                continue;
            }
            parent[v] = id;
            u = v;
        }
    }
    return r.result(level);
}

}  // namespace ps3
