#include "ps3/graph_sets.h"

namespace ps3 {

std::vector<VertexId> vertex_cover(const Graph& g) {
    // CH 8.4：极大匹配的端点覆盖所有边，每个端点只出现一次。
    std::vector<VertexId> result;
    for (int id : edge_dominate(g)) {
        const auto& e = g.edge(id);
        result.push_back(e.u);
        result.push_back(e.v);
    }
    return result;
}

}  // namespace ps3
