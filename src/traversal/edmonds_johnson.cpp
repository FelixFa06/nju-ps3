#include "ps3/traversal.h"

#include <cstdint>
#include <limits>
#include <numeric>
#include <utility>

#include "../core/validation.h"
#include "../matching/weighted_blossom.h"
#include "ps3/shortest_paths.h"

namespace ps3 {

std::optional<PostmanResult> edmonds_johnson(const Graph& g) {
    detail::require_undirected(g);
    for (const auto& e : g.edges()) {
        if (e.weight < 0) throw std::invalid_argument("邮递路线要求边权非负");
    }
    std::vector<VertexId> odd;
    for (VertexId u = 0; u < g.vertex_count(); ++u) {
        if (g.degree(u) % 2) odd.push_back(u);
    }

    Graph augmented = g;
    std::vector<EdgeId> original(g.edge_count());
    std::iota(original.begin(), original.end(), 0);
    if (!odd.empty()) {
        // 先排除分处不同分支的道路。孤立点不影响邮递路线。
        const auto search = dfs(g, odd.front());
        for (VertexId u = 0; u < g.vertex_count(); ++u) {
            if (g.degree(u) && search.component[u] == -1) return std::nullopt;
        }
        const auto paths = floyd_warshall(g).value();
        const int t = static_cast<int>(odd.size());
        std::vector<std::vector<Distance>> cost(t, std::vector<Distance>(t));
        for (int i = 0; i < t; ++i) {
            for (int j = 0; j < t; ++j) cost[i][j] = *paths[odd[i]].distance[odd[j]];
        }
        const auto mate = detail::minimum_weight_pairing(cost);
        for (int i = 0; i < t; ++i) {
            if (i > mate[i]) continue;
            const auto u = odd[i];
            // 每对复制一条最短路，重合的零权边也按经过次数复制。
            for (auto v = odd[mate[i]]; v != u; v = paths[u].parent[v]) {
                const auto id = paths[u].parent_edge[v];
                const auto& e = g.edge(id);
                if (g.is_weighted()) augmented.add_edge(e.u, e.v, e.weight);
                else augmented.add_edge(e.u, e.v);
                original.push_back(id);
            }
        }
    }

    auto tour = hierholzer(augmented, true);
    if (!tour) return std::nullopt;
    __int128_t total = 0;
    for (auto& id : tour->edges) {
        id = original[id];
        total += g.edge(id).weight;
    }
    if (total > std::numeric_limits<Cost>::max()) throw std::overflow_error("邮递路线权和溢出");
    return PostmanResult{static_cast<Cost>(total), std::move(tour->vertices), std::move(tour->edges)};
}

}  // namespace ps3
