#ifndef PS3_PLANARITY_H
#define PS3_PLANARITY_H

#include "ps3/graph.h"

namespace ps3 {

// 简单无向图的可平面性判定。忽略权值，允许孤立点和多个连通分支。
bool is_planar(const Graph& g);

}  // namespace ps3

#endif  // PS3_PLANARITY_H
