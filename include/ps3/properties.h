#ifndef PS3_PROPERTIES_H
#define PS3_PROPERTIES_H

#include "ps3/graph.h"

namespace ps3 {

bool has_self_loop(const Graph& graph);
// 只比较端点，有向图还区分方向。权值不影响重边判定。
bool has_parallel_edges(const Graph& graph);
// 简单图既没有自环，也没有重边。
bool is_simple(const Graph& graph);

}  // namespace ps3

#endif  // PS3_PROPERTIES_H
