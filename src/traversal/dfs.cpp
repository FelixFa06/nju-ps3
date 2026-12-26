#include "internal.h"

namespace ps3 {
namespace {

DFSResult search(const Graph& g, int first, int end) {
    const int n = g.vertex_count();
    DFSResult result;
    result.component.assign(n, -1);
    result.parent.assign(n, INVALID_VERTEX);

    // next[u] 记录扫描位置，沿 parent 回溯时接着扫描。
    std::vector<std::size_t> next(n);
    for (int root = first; root < end; ++root) {
        if (result.component[root] != -1) continue;
        const int label = result.component_count++;
        int u = root;
        while (u != INVALID_VERTEX) {
            if (result.component[u] == -1) {
                result.component[u] = label;
                result.order.push_back(u);
            }
            const auto adj = g.adj(u);
            if (next[u] == adj.size()) {
                u = result.parent[u];
                continue;
            }
            const int v = adj[next[u]++].to;
            if (result.component[v] != -1) continue;
            result.parent[v] = u;
            u = v;
        }
    }
    return result;
}

}  // namespace

DFSResult dfs(const Graph& g, VertexId source) {
    detail::require_undirected(g);
    if (source < 0 || source >= g.vertex_count()) throw std::out_of_range("起点编号越界");
    return search(g, source, source + 1);
}

DFSResult dfs(const Graph& g) {
    detail::require_undirected(g);
    return search(g, 0, g.vertex_count());
}

bool is_connected(const Graph& g) {
    return dfs(g).component_count == 1;
}

bool connected(const Graph& g, VertexId u, VertexId v) {
    if (v < 0 || v >= g.vertex_count()) throw std::out_of_range("终点编号越界");
    return dfs(g, u).component[v] != -1;
}

bool is_tree(const Graph& g) {
    detail::require_undirected(g);
    return g.edge_count() == g.vertex_count() - 1 && is_connected(g);
}

bool is_forest(const Graph& g) {
    return g.edge_count() == g.vertex_count() - dfs(g).component_count;
}

}  // namespace ps3
