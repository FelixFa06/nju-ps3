#include "common.h"

#include <set>
#include <utility>

namespace ps3 {

ShortestPaths detail::dijkstra_with_potential(const Graph& g, VertexId source,
                                             const std::vector<Wide>& h) {
    Labels labels(g.vertex_count());
    labels.set_source(source);
    std::set<std::pair<Wide, VertexId>> queue;
    queue.emplace(0, source);
    while (!queue.empty()) {
        const auto [du, u] = *queue.begin();
        queue.erase(queue.begin());
        for (auto [v, id] : g.adj(u)) {
            const Wide w = g.edge(id).weight + h[u] - h[v];
            const Wide old = labels.d[v];
            if (labels.relax(v, du + w, u, id)) {
                if (old != INF) queue.erase({old, v});
                queue.emplace(labels.d[v], v);
            }
        }
    }
    // 零势对应普通 Dijkstra。Johnson 需还原为原图距离后再检查范围。
    for (VertexId v = 0; v < g.vertex_count(); ++v) {
        if (labels.d[v] != INF) labels.d[v] += h[v] - h[source];
    }
    return labels.finish();
}

ShortestPaths dijkstra(const Graph& g, VertexId source) {
    for (const auto& e : g.edges()) {
        if (e.weight < 0) throw std::invalid_argument("Dijkstra 要求边权非负");
    }
    return detail::dijkstra_with_potential(g, source, std::vector<detail::Wide>(g.vertex_count(), 0));
}

}  // namespace ps3
