#ifndef PS3_MST_COMMON_H
#define PS3_MST_COMMON_H

#include <cstdint>
#include <limits>
#include <utility>

#include "../core/validation.h"
#include "ps3/mst.h"

namespace ps3::detail {

// 两种算法都维持森林。先检查边数，再计算整棵树的权和，允许正负抵消。
inline std::optional<MSTResult> finish_mst(const Graph& g, std::vector<EdgeId> edges) {
    if (static_cast<int>(edges.size()) != g.vertex_count() - 1) return std::nullopt;
    __int128_t total = 0;
    for (auto id : edges) total += g.edge(id).weight;
    if (total < std::numeric_limits<Weight>::min() || total > std::numeric_limits<Weight>::max()) {
        throw std::overflow_error("最小生成树权和溢出");
    }
    return MSTResult{static_cast<Weight>(total), std::move(edges)};
}

}  // namespace ps3::detail

#endif  // PS3_MST_COMMON_H
