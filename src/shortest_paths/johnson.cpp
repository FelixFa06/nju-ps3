#include "common.h"

#include <algorithm>

namespace ps3 {

std::optional<AllPairsShortestPaths> johnson(const Graph& g) {
    const int n = g.vertex_count();
    // 省去虚拟源点，直接从它的 n 条零权出弧松弛后的状态开始。
    detail::Labels potential(n);
    std::fill(potential.d.begin(), potential.d.end(), 0);
    if (!detail::bellman_ford_rounds(g, potential)) return std::nullopt;

    AllPairsShortestPaths rows;
    rows.reserve(n);
    for (VertexId s = 0; s < n; ++s) {
        rows.push_back(detail::dijkstra_with_potential(g, s, potential.d));
    }
    return rows;
}

}  // namespace ps3
