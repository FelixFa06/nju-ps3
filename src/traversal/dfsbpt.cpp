#include "ps3/traversal.h"

namespace ps3 {

std::optional<std::vector<int>> dfsbpt(const Graph& g) {
    const auto forest = dfs(g);
    std::vector<int> part(g.vertex_count());
    // DFS 先访问父顶点。每个分支从 0 开始，树边两端分属不同部分。
    for (VertexId u : forest.order) {
        const auto p = forest.parent[u];
        if (p != INVALID_VERTEX) part[u] = 1 - part[p];
    }
    for (const auto& edge : g.edges()) {
        if (part[edge.u] == part[edge.v]) return std::nullopt;
    }
    return part;
}

bool is_bipartite(const Graph& g) {
    return dfsbpt(g).has_value();
}

}  // namespace ps3
