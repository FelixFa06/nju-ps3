#include "ps3/connectivity.h"
#include "../core/validation.h"
#include "ps3/flow.h"

#include <algorithm>

namespace ps3 {

int edge_connectivity(const Graph& g) {
    detail::require_undirected(g);
    const int n = g.vertex_count();
    if (n < 2 || !is_connected(g)) return 0;
    if (!dfscv(g).cut_edges.empty()) return 1;

    // 每条跨割的无向边恰有一个方向从 S 进入 T。
    FlowNetwork network(n, 0, 1);
    for (auto [u, v, w] : g.edges()) {
        if (u == v) continue;
        network.add_arc(u, v, 1);
        network.add_arc(v, u, 1);
    }
    // 任一全局最小割都会把 0 与至少一个汇点分开。
    int best = g.edge_count();
    for (int t = 1; t < n && best > 2; ++t) {
        network.set_terminals(0, t);
        best = std::min(best, static_cast<int>(dinic(network).value));
    }
    return best;
}

}  // namespace ps3
