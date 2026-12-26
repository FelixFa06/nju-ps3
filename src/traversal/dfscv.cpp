#include "internal.h"

#include <algorithm>

namespace ps3 {

CutResult detail::find_cuts(const Graph& g, const std::vector<bool>& removed) {
    require_undirected(g);
    struct Frame {
        VertexId u;
        EdgeId parent_edge;
        std::size_t next = 0;
        int children = 0;
    };
    const int n = g.vertex_count();
    std::vector<int> dfn(n), low(n);
    std::vector<bool> cut(n);
    std::vector<Frame> stack;
    CutResult result;
    int time = 0;
    for (VertexId root = 0; root < n; ++root) {
        if (dfn[root]) continue;
        dfn[root] = low[root] = ++time;
        stack.push_back({root, INVALID_EDGE});
        while (!stack.empty()) {
            auto& frame = stack.back();
            const auto u = frame.u;
            const auto adj = g.adj(u);
            if (frame.next < adj.size()) {
                const auto [v, id] = adj[frame.next++];
                // 另一条通向父顶点的平行边仍是后向边。
                if (id == frame.parent_edge || (!removed.empty() && removed[id])) continue;
                if (dfn[v]) {
                    low[u] = std::min(low[u], dfn[v]);
                } else {
                    ++frame.children;
                    dfn[v] = low[v] = ++time;
                    stack.push_back({v, id});
                }
                continue;
            }

            // 回溯时子树的 low 已确定。等号表示能回到父顶点，但到不了更早的祖先。
            const auto edge = frame.parent_edge;
            if (edge == INVALID_EDGE) cut[u] = frame.children >= 2;
            stack.pop_back();
            if (stack.empty()) continue;
            const auto p = stack.back().u;
            low[p] = std::min(low[p], low[u]);
            if (p != root && low[u] >= dfn[p]) cut[p] = true;
            if (low[u] > dfn[p]) result.cut_edges.push_back(edge);
        }
    }
    for (VertexId u = 0; u < n; ++u) {
        if (cut[u]) result.cut_vertices.push_back(u);
    }
    return result;
}

CutResult dfscv(const Graph& g) {
    return detail::find_cuts(g, {});
}

}  // namespace ps3
