#include "common.h"

namespace ps3 {

std::optional<AllPairsShortestPaths> floyd_warshall(const Graph& g) {
    const int n = g.vertex_count();
    std::vector<detail::Labels> rows;
    rows.reserve(n);
    for (VertexId i = 0; i < n; ++i) {
        auto& row = rows.emplace_back(n);
        row.set_source(i);
        for (auto [j, id] : g.adj(i)) row.relax(j, g.edge(id).weight, i, id);
        if (row.d[i] < 0) return std::nullopt;
    }

    for (VertexId k = 0; k < n; ++k) {
        const auto& via = rows[k];
        for (VertexId i = 0; i < n; ++i) {
            auto& row = rows[i];
            if (row.d[k] == detail::INF) continue;
            for (VertexId j = 0; j < n; ++j) {
                if (via.d[j] == detail::INF) continue;
                // 经 k 改进时，最后一条边属于 k 到 j 的那一段。
                row.relax(j, row.d[k] + via.d[j], via.parent[j], via.parent_edge[j]);
                if (i == j && row.d[i] < 0) return std::nullopt;
            }
        }
    }

    AllPairsShortestPaths result;
    result.reserve(n);
    for (auto& row : rows) result.push_back(row.finish());
    return result;
}

}  // namespace ps3
