#include "residual_network.h"

#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>

namespace ps3::detail {

ResidualNetwork::ResidualNetwork(const FlowNetwork& network)
    : s(network.source()), t(network.sink()), adj(network.graph().vertex_count()) {
    arcs.reserve(2 * network.graph().edges().size());
    for (auto [u, v, c] : network.graph().edges()) {
        adj[u].push_back(arcs.size());
        arcs.push_back({v, c});
        adj[v].push_back(arcs.size());
        arcs.push_back({u, 0});
    }
}

// EK 记录最短增广路的父弧，Dinic 只需要分层。
bool ResidualNetwork::bfs(std::vector<int>& level, std::vector<std::size_t>* parent) const {
    std::fill(level.begin(), level.end(), -1);
    std::queue<int> q;
    level[s] = 0;
    q.push(s);
    while (!q.empty()) {
        const int u = q.front();
        q.pop();
        for (auto id : adj[u]) {
            const auto [v, cap] = arcs[id];
            if (!cap || level[v] != -1) continue;
            level[v] = level[u] + 1;
            if (parent) (*parent)[v] = id;
            q.push(v);
        }
    }
    return level[t] != -1;
}

void ResidualNetwork::augment(const std::vector<std::size_t>& parent) {
    Capacity delta = std::numeric_limits<Capacity>::max();
    for (int v = t; v != s; v = arcs[parent[v] ^ 1].to) {
        delta = std::min(delta, arcs[parent[v]].cap);
    }
    if (delta > std::numeric_limits<Capacity>::max() - value) {
        throw std::overflow_error("最大流值超出容量类型范围");
    }
    value += delta;
    for (int v = t; v != s; v = arcs[parent[v] ^ 1].to) {
        arcs[parent[v]].cap -= delta;
        arcs[parent[v] ^ 1].cap += delta;
    }
}

MaxFlowResult ResidualNetwork::result(const std::vector<int>& level) const {
    MaxFlowResult result{value, {}, {}};
    result.flow.reserve(arcs.size() / 2);
    for (std::size_t i = 1; i < arcs.size(); i += 2) result.flow.push_back(arcs[i].cap);
    // 最后一次搜索未到达汇，已访问的顶点恰好构成最小割的源侧。
    result.source_side.reserve(level.size());
    for (int d : level) result.source_side.push_back(d != -1);
    return result;
}

}  // namespace ps3::detail
