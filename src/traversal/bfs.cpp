#include "ps3/traversal.h"
#include "../core/validation.h"

namespace ps3 {

BFSResult bfs(const Graph& g, VertexId source) {
    detail::require_undirected(g);
    if (g.is_weighted()) throw std::invalid_argument("BFS 距离仅适用于无权图");
    const int n = g.vertex_count();
    if (source < 0 || source >= n) throw std::out_of_range("起点编号越界");
    BFSResult result;
    result.distance.resize(n);
    result.parent.assign(n, INVALID_VERTEX);
    result.parent_edge.assign(n, INVALID_EDGE);
    result.distance[source] = 0;
    result.order.push_back(source);
    // 访问序列兼作队列。首次入队时确定最短距离和一条最短路的前驱。
    for (std::size_t head = 0; head < result.order.size(); ++head) {
        const auto u = result.order[head];
        for (auto [v, id] : g.adj(u)) {
            if (result.distance[v]) continue;
            result.distance[v] = *result.distance[u] + 1;
            result.parent[v] = u;
            result.parent_edge[v] = id;
            result.order.push_back(v);
        }
    }
    return result;
}

std::optional<std::vector<VertexId>> BFSResult::path_to(VertexId target) const {
    const auto d = distance.at(target);
    if (!d) return std::nullopt;
    // 最短路上每个顶点到起点的距离就是它在路径中的下标。
    std::vector<VertexId> path(*d + 1);
    for (auto v = target; v != INVALID_VERTEX; v = parent[v]) {
        path[*distance[v]] = v;
    }
    return path;
}

}  // namespace ps3
