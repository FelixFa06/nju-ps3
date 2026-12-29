#ifndef PS3_GRAPH_SETS_COMMON_H
#define PS3_GRAPH_SETS_COMMON_H

#include "ps3/properties.h"
#include "ps3/graph_sets.h"

#include <stdexcept>

namespace ps3::detail {

inline void require_simple_undirected(const Graph& g) {
    if (g.is_directed() || !is_simple(g)) {
        throw std::invalid_argument("独立、覆盖和支配要求简单无向图");
    }
}

}  // namespace ps3::detail

#endif  // PS3_GRAPH_SETS_COMMON_H
