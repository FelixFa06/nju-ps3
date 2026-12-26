#include "ps3/ps3.h"
#include "test.h"

#include <algorithm>

using namespace ps3;

namespace {

// 直接按定义删点或删边，用分支数的变化独立核对 low 判据。
int count_after_deletion(const Graph& g, VertexId vertex, EdgeId edge) {
    std::vector<bool> seen(g.vertex_count());
    if (vertex != INVALID_VERTEX) seen[vertex] = true;
    int count = 0;
    for (VertexId root = 0; root < g.vertex_count(); ++root) {
        if (seen[root]) continue;
        ++count;
        std::vector<VertexId> queue{root};
        seen[root] = true;
        for (std::size_t i = 0; i < queue.size(); ++i) {
            for (auto [v, id] : g.adj(queue[i])) {
                if (id == edge || seen[v]) continue;
                seen[v] = true;
                queue.push_back(v);
            }
        }
    }
    return count;
}

void check_cuts(const Graph& g) {
    const auto k = count_after_deletion(g, INVALID_VERTEX, INVALID_EDGE);
    CHECK(dfs(g).component_count == k);
    std::vector<int> points, bridges;
    for (VertexId u = 0; u < g.vertex_count(); ++u) {
        if (count_after_deletion(g, u, INVALID_EDGE) > k) points.push_back(u);
    }
    for (EdgeId id = 0; id < g.edge_count(); ++id) {
        if (count_after_deletion(g, INVALID_VERTEX, id) > k) bridges.push_back(id);
    }
    auto cuts = dfscv(g);
    std::sort(cuts.cut_edges.begin(), cuts.cut_edges.end());
    CHECK(cuts.cut_vertices == points);
    CHECK(cuts.cut_edges == bridges);
}

void check_parts(const Graph& g) {
    // 穷举每个顶点所属的部分，验证判定结果以及返回的二划分。
    bool possible = false;
    for (int mask = 0; mask < (1 << g.vertex_count()); ++mask) {
        if (std::all_of(g.edges().begin(), g.edges().end(), [mask](const Edge& e) {
                return ((mask >> e.u) & 1) != ((mask >> e.v) & 1);
            })) {
            possible = true;
            break;
        }
    }
    const auto part = dfsbpt(g);
    CHECK(part.has_value() == possible);
    if (!part) return;
    CHECK(part->size() == static_cast<std::size_t>(g.vertex_count()));
    for (auto value : *part) CHECK(value == 0 || value == 1);
    for (const auto& e : g.edges()) CHECK((*part)[e.u] != (*part)[e.v]);
}

}  // namespace

TEST(all_five_vertex_simple_graphs) {
    for (int mask = 0; mask < 1024; ++mask) {
        Graph g(5);
        int bit = 1;
        for (int u = 0; u < 5; ++u) {
            for (int v = 0; v < u; ++v) {
                if (bit & mask) g.add_edge(u, v);
                bit <<= 1;
            }
        }
        check_cuts(g);
        check_parts(g);
    }
}

TEST(three_vertex_graphs_with_loops_and_parallel_edges) {
    for (int code = 0; code < 729; ++code) {
        Graph g(3);
        int digits = code;
        for (int u = 0; u < 3; ++u) {
            for (int v = 0; v <= u; ++v) {
                for (int i = 0; i < digits % 3; ++i) g.add_edge(u, v);
                digits /= 3;
            }
        }
        check_cuts(g);
        check_parts(g);
    }
}
