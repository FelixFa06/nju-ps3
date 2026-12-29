#ifndef PS3_GRAPH_SETS_H
#define PS3_GRAPH_SETS_H

#include <optional>
#include <vector>

#include "ps3/graph.h"

namespace ps3 {

// CH 第 8 章。仅接受简单无向图，忽略权值。结果使用原图编号。
// 前两项求精确解。有孤立点时不存在边覆盖，返回 nullopt。
std::vector<EdgeId> edge_independent(const Graph& g);
std::optional<std::vector<EdgeId>> edge_cover(const Graph& g);

// 以下四项为近似解。边支配集与点覆盖集共享同一个贪心极大匹配。
std::vector<EdgeId> edge_dominate(const Graph& g);
std::vector<VertexId> vertex_independent(const Graph& g);
std::vector<VertexId> vertex_cover(const Graph& g);
// 默认按闭邻域的新增支配数选点。教材算法 8.5 仅从尚未被支配的点中选择。
std::vector<VertexId> vertex_dominate(const Graph& g, bool textbook = false);

}  // namespace ps3

#endif  // PS3_GRAPH_SETS_H
