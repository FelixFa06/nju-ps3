#include "residual_network.h"

#include <algorithm>

namespace ps3 {

MaxFlowResult ford_fulkerson(const FlowNetwork& network) {
    detail::ResidualNetwork r(network);
    const int n = network.graph().vertex_count();
    std::vector<int> depth(n);
    std::vector<std::size_t> parent(n), next(n);
    while (true) {
        std::fill(depth.begin(), depth.end(), -1);
        std::fill(next.begin(), next.end(), 0);
        int u = r.s;
        depth[u] = 0;
        // DFS 只走正剩余容量的弧。记录父弧，区分平行弧和撤销流量的反向弧。
        while (u != r.t) {
            if (next[u] == r.adj[u].size()) {
                if (u == r.s) return r.result(depth);
                u = r.arcs[parent[u] ^ 1].to;
                continue;
            }
            const auto id = r.adj[u][next[u]++];
            const auto [v, cap] = r.arcs[id];
            if (!cap || depth[v] != -1) continue;
            depth[v] = depth[u] + 1;
            parent[v] = id;
            u = v;
        }
        r.augment(parent);
    }
}

}  // namespace ps3
