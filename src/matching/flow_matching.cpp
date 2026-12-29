#include "common.h"
#include "ps3/flow.h"
#include "ps3/traversal.h"

#include <limits>
#include <stdexcept>

namespace ps3 {

MatchingResult flow_matching(const Graph& g) {
    const auto part = dfsbpt(g);
    if (!part) throw std::invalid_argument("最大流匹配要求二分图");
    const int n = g.vertex_count();
    if (n > std::numeric_limits<int>::max() - 2) throw std::overflow_error("添加源汇后顶点过多");
    FlowNetwork network(n + 2, n, n + 1);
    // 先按原边号加入 X 到 Y 的弧，再用源、汇限制每个顶点至多匹配一次。
    for (auto [u, v, w] : g.edges()) {
        if ((*part)[u] == 1) std::swap(u, v);
        network.add_arc(u, v, 1);
    }
    for (int u = 0; u < n; ++u) {
        if ((*part)[u] == 0) network.add_arc(n, u, 1);
        else network.add_arc(u, n + 1, 1);
    }
    const auto result = dinic(network);
    std::vector<int> mate(n, INVALID_VERTEX);
    for (int id = 0; id < g.edge_count(); ++id) {
        if (!result.flow[id]) continue;
        const auto& e = g.edge(id);
        mate[e.u] = e.v;
        mate[e.v] = e.u;
    }
    return detail::matching_result(g, std::move(mate));
}

}  // namespace ps3
