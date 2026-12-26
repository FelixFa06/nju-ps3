#ifndef PS3_TRAVERSAL_INTERNAL_H
#define PS3_TRAVERSAL_INTERNAL_H

#include <stdexcept>

#include "ps3/traversal.h"

namespace ps3::detail {

inline void require_undirected(const Graph& g) {
    if (g.is_directed()) throw std::invalid_argument("此算法仅适用于无向图");
}

// 空掩码表示保留所有边。弗勒里算法用此接口跳过已走过的边。
CutResult find_cuts(const Graph& g, const std::vector<bool>& removed);

}  // namespace ps3::detail

#endif  // PS3_TRAVERSAL_INTERNAL_H
