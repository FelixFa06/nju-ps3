#include "common.h"

#include <queue>

namespace ps3 {

ShortestPaths dag_shortest_paths(const Graph& g, VertexId source) {
    if (!g.is_directed()) throw std::invalid_argument("DAG 最短路需要有向图");
    const int n = g.vertex_count();
    detail::Labels labels(n);
    labels.set_source(source);
    std::vector<std::size_t> indegree(n);
    std::queue<VertexId> ready;
    for (VertexId u = 0; u < n; ++u) {
        indegree[u] = g.in_degree(u);
        if (indegree[u] == 0) ready.push(u);
    }
    int processed = 0;
    while (!ready.empty()) {
        const auto u = ready.front();
        ready.pop();
        ++processed;
        for (auto [v, id] : g.out_adj(u)) {
            if (labels.d[u] != detail::INF) {
                labels.relax(v, labels.d[u] + g.edge(id).weight, u, id);
            }
            // 不可达顶点也参与拓扑排序，检查全图是否有圈。
            if (--indegree[v] == 0) ready.push(v);
        }
    }
    if (processed != n) throw std::invalid_argument("DAG 最短路要求全图无圈");
    return labels.finish();
}

}  // namespace ps3
