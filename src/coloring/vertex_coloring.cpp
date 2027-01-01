#include "ps3/coloring.h"
#include "../core/validation.h"

#include <algorithm>
#include <numeric>

namespace ps3 {

ColoringResult vertex_coloring(const Graph& g) {
    detail::require_simple_undirected(g);
    const int n = g.vertex_count();
    std::vector<int> order(n), seen(n + 1ULL, -1);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int u, int v) {
        if (g.degree(u) != g.degree(v)) return g.degree(u) > g.degree(v);
        return u < v;
    });

    ColoringResult result{0, std::vector<int>(n)};
    for (int u : order) {
        // 以 u 为时间戳，只需试到 d(u)+1。
        for (auto [v, id] : g.adj(u)) seen[result.color[v]] = u;
        int c = 1;
        while (seen[c] == u) ++c;
        result.color[u] = c;
        result.color_count = std::max(result.color_count, c);
    }
    return result;
}

}  // namespace ps3
