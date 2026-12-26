#ifndef PS3_MATCHING_COMMON_H
#define PS3_MATCHING_COMMON_H

#include "ps3/matching.h"

#include <utility>

namespace ps3::detail {

// 从未饱和的终点 v 回溯。先走非匹配边到 u，再沿 u 原来的匹配边继续。
inline void augment(std::vector<int>& mate, const std::vector<int>& parent, int v) {
    while (v != INVALID_VERTEX) {
        const int u = parent[v];
        const int next = mate[u];
        mate[u] = v;
        mate[v] = u;
        v = next;
    }
}

// 每对只从较小的端点查一次邻接表。平行边取最先加入的一条。
inline MatchingResult matching_result(const Graph& g, std::vector<int> mate) {
    std::vector<EdgeId> edges;
    for (int u = 0; u < g.vertex_count(); ++u) {
        if (mate[u] <= u) continue;
        for (auto [v, id] : g.adj(u)) {
            if (v == mate[u]) {
                edges.push_back(id);
                break;
            }
        }
    }
    return {std::move(mate), std::move(edges)};
}

}  // namespace ps3::detail

#endif  // PS3_MATCHING_COMMON_H
