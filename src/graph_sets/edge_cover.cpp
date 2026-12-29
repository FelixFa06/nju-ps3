#include "common.h"
#include "ps3/matching.h"

namespace ps3 {

std::optional<std::vector<EdgeId>> edge_cover(const Graph& g) {
    detail::require_simple_undirected(g);
    for (int u = 0; u < g.vertex_count(); ++u) {
        if (g.degree(u) == 0) return std::nullopt;
    }
    // CH 8.1：最大匹配的未饱和点两两不相邻，每个点恰需补一条不同的边。
    auto [mate, edges] = blossom(g);
    for (int u = 0; u < g.vertex_count(); ++u) {
        if (mate[u] == INVALID_VERTEX) edges.push_back(g.adj(u).front().id);
    }
    return edges;
}

}  // namespace ps3
