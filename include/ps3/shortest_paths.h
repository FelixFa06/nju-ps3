#ifndef PS3_SHORTEST_PATHS_H
#define PS3_SHORTEST_PATHS_H

#include <optional>
#include <vector>

#include "ps3/graph.h"

namespace ps3 {

struct ShortestPaths {
    std::vector<std::optional<Distance>> distance;  // 不可达为 nullopt。
    std::vector<VertexId> parent;
    std::vector<EdgeId> parent_edge;  // 源点和不可达顶点的两个前驱字段均为 -1。

    std::optional<std::vector<VertexId>> path_to(VertexId target) const;
};

// 无权边按权 1 处理。最终有限距离超出 Distance 时抛出 overflow_error。
// Bellman–Ford 仅在源点可达负圈时返回 nullopt。
std::optional<ShortestPaths> bellman_ford(const Graph& g, VertexId source);
ShortestPaths dag_shortest_paths(const Graph& g, VertexId source);  // 仅限有向无圈图。
ShortestPaths dijkstra(const Graph& g, VertexId source);            // 全图边权非负。

// 按源点编号索引。全图任意位置有负圈时返回 nullopt。
using AllPairsShortestPaths = std::vector<ShortestPaths>;
std::optional<AllPairsShortestPaths> floyd_warshall(const Graph& g);
std::optional<AllPairsShortestPaths> johnson(const Graph& g);

}  // namespace ps3

#endif  // PS3_SHORTEST_PATHS_H
