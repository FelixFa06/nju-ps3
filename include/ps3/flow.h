#ifndef PS3_FLOW_H
#define PS3_FLOW_H

#include "ps3/graph.h"

namespace ps3 {

// 有向赋权图的权值表示非负整数容量。流量由每次求解独立维护。
class FlowNetwork {
public:
    FlowNetwork(int n, VertexId source, VertexId sink);
    FlowNetwork(Graph graph, VertexId source, VertexId sink);

    const Graph& graph() const { return graph_; }
    VertexId source() const { return source_; }
    VertexId sink() const { return sink_; }
    Capacity capacity(EdgeId id) const { return graph_.edge(id).weight; }

    EdgeId add_arc(VertexId u, VertexId v, Capacity capacity);
    void set_terminals(VertexId source, VertexId sink);

private:
    Graph graph_;
    VertexId source_, sink_;
};

struct MaxFlowResult {
    Capacity value;
    std::vector<Capacity> flow;      // 按原弧编号索引。
    std::vector<bool> source_side;   // 最终剩余网络中从源可达的顶点。
};

MaxFlowResult ford_fulkerson(const FlowNetwork& network);
MaxFlowResult edmonds_karp(const FlowNetwork& network);
MaxFlowResult dinic(const FlowNetwork& network);

// 从源侧划分提取 S 到 T 的原弧编号，含零容量弧。
std::vector<EdgeId> cut_edges(const Graph& graph, const std::vector<bool>& source_side);

// 两组端点均非空、无重复且互不相交。结果仅包含原图顶点和原弧。
MaxFlowResult multi_source_max_flow(const Graph& graph, std::span<const VertexId> sources,
                                    std::span<const VertexId> sinks);

}  // namespace ps3

#endif  // PS3_FLOW_H
