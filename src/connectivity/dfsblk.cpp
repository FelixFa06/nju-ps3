#include "ps3/connectivity.h"
#include "../core/validation.h"

#include <algorithm>

namespace ps3 {

std::vector<Block> dfsblk(const Graph& g) {
    detail::require_undirected(g);
    const int n = g.vertex_count();
    std::vector<int> dfn(n), low(n), parent(n, INVALID_VERTEX), parent_edge(n, INVALID_EDGE);
    std::vector<std::size_t> next(n);
    std::vector<EdgeId> stack, seen(n, INVALID_EDGE);
    std::vector<Block> blocks;
    int time = 0;

    // 弹到树边 first 为止。用它的编号标记本块已输出的顶点。
    auto pop_block = [&](EdgeId first) {
        auto& block = blocks.emplace_back();
        EdgeId id;
        do {
            id = stack.back();
            stack.pop_back();
            block.edges.push_back(id);
            const auto& e = g.edge(id);
            for (int v : {e.u, e.v}) {
                if (seen[v] == first) continue;
                seen[v] = first;
                block.vertices.push_back(v);
            }
        } while (id != first);
    };

    for (int root = 0; root < n; ++root) {
        if (dfn[root]) continue;
        if (g.degree(root) == 0) blocks.push_back({{root}, {}});
        int u = root;
        dfn[u] = low[u] = ++time;
        while (true) {
            const auto adj = g.adj(u);
            if (next[u] == adj.size()) {
                if (u == root) break;
                const int p = parent[u];
                low[p] = std::min(low[p], low[u]);
                // 即使 p 是根，第一个孩子回溯时也要出块。
                if (low[u] >= dfn[p]) pop_block(parent_edge[u]);
                u = p;
                continue;
            }
            const auto [v, id] = adj[next[u]++];
            if (u == v) throw std::invalid_argument("DFSBlk 不支持自环");
            if (id == parent_edge[u]) continue;
            if (!dfn[v]) {
                stack.push_back(id);
                parent[v] = u;
                parent_edge[v] = id;
                dfn[v] = low[v] = ++time;
                u = v;
            } else if (dfn[v] < dfn[u]) {
                stack.push_back(id);
                low[u] = std::min(low[u], dfn[v]);
            }
        }
    }
    return blocks;
}

}  // namespace ps3
