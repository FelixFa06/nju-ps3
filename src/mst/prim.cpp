#include "common.h"

#include <set>

namespace ps3 {

std::optional<MSTResult> prim(const Graph& g) {
    detail::require_undirected(g);
    const int n = g.vertex_count();
    if (n == 0) return std::nullopt;
    std::vector<bool> selected(n);
    std::vector<EdgeId> best(n, INVALID_EDGE), edges;
    std::set<std::pair<Weight, VertexId>> queue{{0, 0}};
    while (!queue.empty()) {
        const auto u = queue.begin()->second;
        queue.erase(queue.begin());
        selected[u] = true;
        if (best[u] != INVALID_EDGE) edges.push_back(best[u]);
        for (auto [v, id] : g.adj(u)) {
            if (selected[v]) continue;
            // best[v] 记录从树到 v 的最轻边，保留原边号以区分平行边。
            const auto w = g.edge(id).weight;
            if (best[v] != INVALID_EDGE) {
                const auto old = g.edge(best[v]).weight;
                if (w >= old) continue;
                queue.erase({old, v});
            }
            best[v] = id;
            queue.emplace(w, v);
        }
    }
    return detail::finish_mst(g, std::move(edges));
}

}  // namespace ps3
