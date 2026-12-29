#ifndef PS3_MATCHING_H
#define PS3_MATCHING_H

#include <vector>

#include "ps3/graph.h"

namespace ps3 {

struct MatchingResult {
    std::vector<VertexId> mate;  // 未饱和顶点的配偶为 INVALID_VERTEX。
    std::vector<EdgeId> edges;   // 匹配的原边号，按每对端点中较小者升序排列。

    int size() const { return static_cast<int>(edges.size()); }
    bool is_perfect() const { return 2 * edges.size() == mate.size(); }
};

// 无自环无向图的最大匹配，允许平行边，忽略权值。
// 前三项自动二划分，非二分图抛出 std::invalid_argument。
MatchingResult hungarian(const Graph& g);
MatchingResult hopcroft_karp(const Graph& g);
MatchingResult flow_matching(const Graph& g);
MatchingResult blossom(const Graph& g);

}  // namespace ps3

#endif  // PS3_MATCHING_H
