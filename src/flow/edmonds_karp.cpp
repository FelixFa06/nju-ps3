#include "residual_network.h"

namespace ps3 {

MaxFlowResult edmonds_karp(const FlowNetwork& network) {
    detail::ResidualNetwork r(network);
    const int n = network.graph().vertex_count();
    std::vector<int> level(n);
    std::vector<std::size_t> parent(n);
    // 每次 BFS 只取一条弧数最少的增广路。
    while (r.bfs(level, &parent)) r.augment(parent);
    return r.result(level);
}

}  // namespace ps3
