#include "internal.h"

namespace ps3 {
namespace {

DFSResult search(const Graph& g, std::optional<VertexId> source) {
    detail::require_undirected(g);
    const int n = g.vertex_count();
    if (source && (*source < 0 || *source >= n)) throw std::out_of_range("起点编号越界");
    DFSResult result;
    result.component.assign(n, -1);
    result.parent.assign(n, INVALID_VERTEX);

    // 每个栈帧保留下一个待扫描的邻接项，访问顺序与递归 DFS 相同。
    struct Frame {
        VertexId u;
        std::size_t next;
    };
    std::vector<Frame> stack;
    const int end = source ? *source + 1 : n;
    for (VertexId root = source.value_or(0); root < end; ++root) {
        if (result.component[root] != -1) continue;
        const int label = result.component_count++;
        result.component[root] = label;
        result.order.push_back(root);
        stack.push_back({root, 0});
        while (!stack.empty()) {
            auto& [u, next] = stack.back();
            const auto adj = g.adj(u);
            if (next == adj.size()) {
                stack.pop_back();
                continue;
            }
            const auto v = adj[next++].to;
            if (result.component[v] != -1) continue;
            result.component[v] = label;
            result.parent[v] = u;
            result.order.push_back(v);
            stack.push_back({v, 0});
        }
    }
    return result;
}

}  // namespace

DFSResult dfs(const Graph& g, VertexId source) {
    return search(g, source);
}

DFSResult dfs(const Graph& g) {
    return search(g, std::nullopt);
}

bool is_connected(const Graph& g) {
    return dfs(g).component_count == 1;
}

bool connected(const Graph& g, VertexId u, VertexId v) {
    if (v < 0 || v >= g.vertex_count()) throw std::out_of_range("终点编号越界");
    return dfs(g, u).component[v] != -1;
}

bool is_tree(const Graph& g) {
    return is_connected(g) && g.edge_count() == g.vertex_count() - 1;
}

bool is_forest(const Graph& g) {
    return g.edge_count() == g.vertex_count() - dfs(g).component_count;
}

}  // namespace ps3
