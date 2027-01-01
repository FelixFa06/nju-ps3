#ifndef PS3_COLORING_H
#define PS3_COLORING_H

#include "ps3/graph.h"

namespace ps3 {

// 仅用于简单无向图，忽略权值。按原边号或顶点编号返回 1 到 color_count 的颜色。
struct ColoringResult {
    int color_count = 0;
    std::vector<int> color;
};

ColoringResult dcec(const Graph& g);             // 二分图最优 Δ 边染色。
ColoringResult misra_gries(const Graph& g);      // 至多 Δ+1 色的边染色。
ColoringResult vertex_coloring(const Graph& g);  // 按度降序贪心点染色。

}  // namespace ps3

#endif  // PS3_COLORING_H
