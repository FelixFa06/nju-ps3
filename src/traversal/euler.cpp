#include "ps3/euler.h"

#include <algorithm>

#include "internal.h"

namespace ps3 {
namespace {

// 忽略孤立点。开迹从奇度顶点出发，闭迹从任意非孤立点出发。
VertexId euler_start(const Graph& g, bool require_circuit) {
    detail::require_undirected(g);
    if (g.vertex_count() == 0) return INVALID_VERTEX;
    if (g.edge_count() == 0) return 0;
    const auto forest = dfs(g);
    VertexId first = INVALID_VERTEX, first_odd = INVALID_VERTEX;
    int odd = 0;
    for (VertexId u = 0; u < g.vertex_count(); ++u) {
        if (g.degree(u) == 0) continue;
        if (first == INVALID_VERTEX) first = u;
        if (forest.component[u] != forest.component[first]) return INVALID_VERTEX;
        if (g.degree(u) % 2 == 1) {
            if (++odd > 2 || require_circuit) return INVALID_VERTEX;
            if (first_odd == INVALID_VERTEX) first_odd = u;
        }
    }
    return odd == 2 ? first_odd : first;
}

}  // namespace

bool has_euler_trail(const Graph& g) {
    return euler_start(g, false) != INVALID_VERTEX;
}

bool has_euler_circuit(const Graph& g) {
    return euler_start(g, true) != INVALID_VERTEX;
}

std::optional<Trail> fleury(const Graph& g, bool require_circuit) {
    auto u = euler_start(g, require_circuit);
    if (u == INVALID_VERTEX) return std::nullopt;
    Trail trail;
    trail.vertices.push_back(u);
    std::vector<bool> used(g.edge_count()), bridge(g.edge_count());
    for (int step = 0; step < g.edge_count(); ++step) {
        // 原图的非割边也可能在剩余图中变为割边。
        const auto cuts = detail::find_cuts(g, used);
        for (auto id : cuts.cut_edges) bridge[id] = true;
        AdjEntry choice{INVALID_VERTEX, INVALID_EDGE};
        for (auto entry : g.adj(u)) {
            if (used[entry.id]) continue;
            choice = entry;
            if (!bridge[entry.id]) break;
        }
        for (auto id : cuts.cut_edges) bridge[id] = false;
        if (choice.id == INVALID_EDGE) throw std::logic_error("欧拉迹提前终止");
        used[choice.id] = true;
        u = choice.to;
        trail.edges.push_back(choice.id);
        trail.vertices.push_back(u);
    }
    return trail;
}

std::optional<Trail> hierholzer(const Graph& g, bool require_circuit) {
    const auto start = euler_start(g, require_circuit);
    if (start == INVALID_VERTEX) return std::nullopt;
    Trail trail;
    std::vector<std::size_t> next(g.vertex_count());
    std::vector<bool> used(g.edge_count());
    std::vector<AdjEntry> stack{{start, INVALID_EDGE}};
    while (!stack.empty()) {
        const auto [u, incoming] = stack.back();
        const auto adj = g.adj(u);
        auto& i = next[u];
        while (i < adj.size() && used[adj[i].id]) ++i;
        if (i < adj.size()) {
            const auto entry = adj[i++];
            used[entry.id] = true;
            stack.push_back(entry);
        } else {
            // 走到尽头才记录顶点和入边，回溯时把新找到的闭迹拼入原迹。
            trail.vertices.push_back(u);
            if (incoming != INVALID_EDGE) trail.edges.push_back(incoming);
            stack.pop_back();
        }
    }
    std::reverse(trail.vertices.begin(), trail.vertices.end());
    std::reverse(trail.edges.begin(), trail.edges.end());
    return trail;
}

}  // namespace ps3
