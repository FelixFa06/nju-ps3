#include "ps3/connectivity.h"

#include <stdexcept>

#include "ps3/traversal.h"

namespace ps3 {

bool is_connected(const Graph& g) {
    return dfs(g).component_count == 1;
}

bool connected(const Graph& g, VertexId u, VertexId v) {
    if (v < 0 || v >= g.vertex_count()) throw std::out_of_range("终点编号越界");
    return dfs(g, u).component[v] != -1;
}

std::vector<std::vector<VertexId>> components(const Graph& g) {
    const auto forest = dfs(g);
    std::vector<std::vector<VertexId>> groups(forest.component_count);
    for (auto u : forest.order) groups[forest.component[u]].push_back(u);
    return groups;
}

}  // namespace ps3
