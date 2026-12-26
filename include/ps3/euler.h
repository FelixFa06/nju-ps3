#ifndef PS3_EULER_H
#define PS3_EULER_H

#include <optional>

#include "ps3/graph.h"

namespace ps3 {

struct Trail {
    std::vector<VertexId> vertices;
    std::vector<EdgeId> edges;  // edges[i] 连接 vertices[i] 和 vertices[i+1]。
};

// 仅用于无向图，忽略权值。欧拉迹包含欧拉回路。
// 零图没有起点。有顶点但无边时返回只含顶点 0 的回路。
bool has_euler_trail(const Graph& g);
bool has_euler_circuit(const Graph& g);
std::optional<Trail> fleury(const Graph& g, bool require_circuit = false);
std::optional<Trail> hierholzer(const Graph& g, bool require_circuit = false);

}  // namespace ps3

#endif  // PS3_EULER_H
