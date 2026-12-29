#include "common.h"

namespace ps3 {

std::vector<EdgeId> edge_dominate(const Graph& g) {
    detail::require_simple_undirected(g);
    // CH 8.2：未选的边至少有一端已饱和，因而与选中的某条边相邻。
    std::vector<bool> saturated(g.vertex_count());
    std::vector<EdgeId> result;
    for (int id = 0; id < g.edge_count(); ++id) {
        const auto& e = g.edge(id);
        if (saturated[e.u] || saturated[e.v]) continue;
        result.push_back(id);
        saturated[e.u] = saturated[e.v] = true;
    }
    return result;
}

}  // namespace ps3
