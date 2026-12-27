#ifndef PS3_SHORTEST_PATHS_COMMON_H
#define PS3_SHORTEST_PATHS_COMMON_H

#include <cstdint>
#include <stdexcept>

#include "ps3/shortest_paths.h"

namespace ps3::detail {

// 简单路至多有 INT_MAX - 1 条边。预留空间给候选距离、负圈检测和重赋权。
using Wide = __int128_t;
inline constexpr Wide INF = Wide{1} << 100;

struct Labels {
    std::vector<Wide> d;
    std::vector<VertexId> parent;
    std::vector<EdgeId> parent_edge;

    explicit Labels(int n) : d(n, INF), parent(n, INVALID_VERTEX), parent_edge(n, INVALID_EDGE) {}

    void set_source(VertexId source) {
        if (source < 0 || source >= static_cast<int>(d.size())) {
            throw std::out_of_range("源点编号越界");
        }
        d[source] = 0;
    }

    bool relax(VertexId v, Wide candidate, VertexId u, EdgeId id) {
        if (candidate >= d[v]) return false;
        d[v] = candidate;
        parent[v] = u;
        parent_edge[v] = id;
        return true;
    }

    ShortestPaths finish();
};

// Johnson 复用这两个过程，保留中间距离的精度。
bool bellman_ford_rounds(const Graph& g, Labels& labels);
ShortestPaths dijkstra_with_potential(const Graph& g, VertexId source, const std::vector<Wide>& h);

}  // namespace ps3::detail

#endif  // PS3_SHORTEST_PATHS_COMMON_H
