#include "common.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace ps3 {

ShortestPaths detail::Labels::finish() {
    ShortestPaths result;
    result.distance.resize(d.size());
    for (std::size_t i = 0; i < d.size(); ++i) {
        if (d[i] == INF) continue;
        if (d[i] < std::numeric_limits<Distance>::min() || d[i] > std::numeric_limits<Distance>::max()) {
            throw std::overflow_error("最短距离超出 Distance 范围");
        }
        result.distance[i] = static_cast<Distance>(d[i]);
    }
    result.parent = std::move(parent);
    result.parent_edge = std::move(parent_edge);
    return result;
}

std::optional<std::vector<VertexId>> ShortestPaths::path_to(VertexId target) const {
    if (!distance.at(target)) return std::nullopt;
    std::vector<VertexId> path;
    for (auto v = target; v != INVALID_VERTEX; v = parent[v]) path.push_back(v);
    std::reverse(path.begin(), path.end());
    return path;
}

}  // namespace ps3
