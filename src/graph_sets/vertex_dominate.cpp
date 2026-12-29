#include "common.h"

namespace ps3 {

std::vector<VertexId> vertex_dominate(const Graph& g, bool textbook) {
    detail::require_simple_undirected(g);
    const int n = g.vertex_count();
    std::vector<bool> dominated(n);
    std::vector<int> gain(n);
    for (int u = 0; u < n; ++u) gain[u] = static_cast<int>(g.degree(u)) + 1;

    // u 首次被支配时，包含 u 的所有闭邻域各少一个未支配点。
    auto mark = [&](int u) {
        if (dominated[u]) return;
        dominated[u] = true;
        --gain[u];
        for (auto [v, id] : g.adj(u)) --gain[v];
    };
    std::vector<VertexId> result;
    while (true) {
        int v = INVALID_VERTEX;
        for (int u = 0; u < n; ++u) {
            // CH 8.5 在剩余图上选最大度点，此时 gain[u] 等于剩余度数加一。
            if (textbook && dominated[u]) continue;
            if (gain[u] > 0 && (v == INVALID_VERTEX || gain[u] > gain[v])) v = u;
        }
        if (v == INVALID_VERTEX) break;
        result.push_back(v);
        mark(v);
        for (auto [u, id] : g.adj(v)) mark(u);
    }
    return result;
}

}  // namespace ps3
