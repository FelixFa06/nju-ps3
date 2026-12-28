#include "common.h"

#include <algorithm>
#include <numeric>

namespace ps3 {

std::optional<MSTResult> kruskal(const Graph& g) {
    detail::require_undirected(g);
    const int n = g.vertex_count();
    std::vector<EdgeId> order(g.edge_count()), edges;
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        const auto x = g.edge(a).weight, y = g.edge(b).weight;
        return x == y ? a < b : x < y;
    });

    // 根记录集合大小的相反数。查找时压缩路径，合并时把小树接到大树上。
    std::vector<int> parent(n, -1);
    auto find = [&](int u) {
        while (parent[u] >= 0) {
            if (parent[parent[u]] >= 0) parent[u] = parent[parent[u]];
            u = parent[u];
        }
        return u;
    };
    for (auto id : order) {
        const auto& e = g.edge(id);
        int a = find(e.u), b = find(e.v);
        if (a == b) continue;
        if (parent[a] > parent[b]) std::swap(a, b);
        parent[a] += parent[b];
        parent[b] = a;
        edges.push_back(id);
        if (static_cast<int>(edges.size()) == n - 1) break;
    }
    return detail::finish_mst(g, std::move(edges));
}

}  // namespace ps3
