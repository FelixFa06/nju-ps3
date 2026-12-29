#include "common.h"
#include "ps3/matching.h"

namespace ps3 {

std::vector<EdgeId> edge_independent(const Graph& g) {
    detail::require_simple_undirected(g);
    return blossom(g).edges;
}

}  // namespace ps3
