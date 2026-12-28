#ifndef PS3_MST_H
#define PS3_MST_H

#include <optional>

#include "ps3/graph.h"

namespace ps3 {

struct MSTResult {
    Weight weight;
    std::vector<EdgeId> edges;  // 选中边的原编号，多解时返回其中一棵。
};

// 仅限无向图，允许负权。零图、非连通图返回 nullopt。
std::optional<MSTResult> prim(const Graph& g);
std::optional<MSTResult> kruskal(const Graph& g);

}  // namespace ps3

#endif  // PS3_MST_H
