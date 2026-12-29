#include "ps3/flow.h"

#include <limits>
#include <stdexcept>
#include <utility>

namespace ps3 {

MaxFlowResult multi_source_max_flow(const Graph& graph, std::span<const VertexId> sources,
                                    std::span<const VertexId> sinks) {
    if (sources.empty() || sinks.empty()) throw std::invalid_argument("源集和汇集不能为空");
    Graph augmented = graph;
    const int s = augmented.add_vertex();
    const int t = augmented.add_vertex();
    FlowNetwork network(std::move(augmented), s, t);
    std::vector<bool> used(graph.vertex_count());
    for (auto group : {sources, sinks}) {
        for (int u : group) {
            if (u < 0 || u >= graph.vertex_count()) throw std::out_of_range("源或汇编号越界");
            if (used[u]) throw std::invalid_argument("源汇编号不能重复或重叠");
            used[u] = true;
        }
    }
    // 用两条平行弧表示比任何可返回流值都大的容量，最小割不会切到辅助弧。
    auto link = [&](int u, int v) {
        network.add_arc(u, v, std::numeric_limits<Capacity>::max());
        network.add_arc(u, v, 1);
    };
    for (int u : sources) link(s, u);
    for (int v : sinks) link(v, t);

    auto result = dinic(network);
    result.flow.resize(graph.edge_count());
    result.source_side.resize(graph.vertex_count());
    return result;
}

}  // namespace ps3
