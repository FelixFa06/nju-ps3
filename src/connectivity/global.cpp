#include "../internal.h"
#include "ps3/flow.h"

#include <algorithm>
#include <limits>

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

int vertex_connectivity(const Graph& g) {
    detail::require_undirected(g);
    const int n = g.vertex_count();
    if (n < 2 || !is_connected(g)) return 0;
    if (!dfscv(g).cut_vertices.empty()) return 1;

    // v 的入点是 v，出点是 v+n。跨点弧容量 n 大于任意有效的点割大小。
    if (n > std::numeric_limits<int>::max() / 2) throw std::overflow_error("拆点后顶点过多");
    FlowNetwork network(2 * n, n, 1);
    for (int v = 0; v < n; ++v) network.add_arc(v, v + n, 1);
    for (auto [u, v, w] : g.edges()) {
        if (u == v) continue;
        network.add_arc(u + n, v, n);
        network.add_arc(v + n, u, n);
    }

    int best = n - 1;  // 完全图没有不相邻点对。
    std::vector<int> neighbor(n, -1);
    for (int s = 0; s < n && best > 2; ++s) {
        for (auto [v, id] : g.adj(s)) neighbor[v] = s;
        for (int t = s + 1; t < n && best > 2; ++t) {
            if (neighbor[t] == s) continue;
            network.set_terminals(s + n, t);  // 绕过两个端点的容量限制。
            best = std::min(best, static_cast<int>(dinic(network).value));
        }
    }
    return best;
}

}  // namespace ps3
