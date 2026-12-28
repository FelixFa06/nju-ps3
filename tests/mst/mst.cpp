#include "ps3/ps3.h"
#include "test.h"

#include <bit>
#include <limits>

using namespace ps3;

namespace {

// 按定义检验候选边集。n-1 条互异边且连通，恰好是一棵生成树。
std::optional<Weight> tree_weight(const Graph& g, const std::vector<EdgeId>& ids) {
    if (static_cast<int>(ids.size()) != g.vertex_count() - 1) return std::nullopt;
    Graph tree(g.vertex_count());
    std::vector<bool> used(g.edge_count());
    Weight total = 0;
    for (auto id : ids) {
        const auto& e = g.edge(id);
        CHECK(!used[id]);
        used[id] = true;
        tree.add_edge(e.u, e.v);
        total += e.weight;
    }
    if (!is_connected(tree)) return std::nullopt;
    return total;
}

void verify_mst(const Graph& g) {
    std::optional<Weight> optimum;
    for (unsigned mask = 0; mask < (1u << g.edge_count()); ++mask) {
        if (std::popcount(mask) != g.vertex_count() - 1) continue;
        std::vector<EdgeId> ids;
        for (int i = 0; i < g.edge_count(); ++i) {
            if (mask >> i & 1) ids.push_back(i);
        }
        const auto w = tree_weight(g, ids);
        if (w && (!optimum || *w < *optimum)) optimum = w;
    }
    for (auto solve : {prim, kruskal}) {
        const auto result = solve(g);
        CHECK(result.has_value() == optimum.has_value());
        if (!result) continue;
        CHECK(result->weight == *optimum);
        CHECK(tree_weight(g, result->edges) == optimum);
    }
}

}  // namespace

TEST(mst_all_four_vertex_graphs) {
    constexpr int weights[] = {0, -2, 0, 3};
    for (int code = 0; code < 4096; ++code) {
        int x = code;
        Graph g(4, Direction::Undirected, WeightMode::Weighted);
        for (int u = 0; u < 4; ++u) {
            for (int v = 0; v < u; ++v) {
                if (x % 4) g.add_edge(u, v, weights[x % 4]);
                x /= 4;
            }
        }
        verify_mst(g);
    }
}

TEST(mst_parallel_loops_and_disconnected) {
    verify_mst(Graph(0));
    verify_mst(Graph(1));
    Graph g(3, Direction::Undirected, WeightMode::Weighted);
    g.add_edge(2, 2, -99);
    g.add_edge(0, 1, 4);
    g.add_edge(1, 0, -1);
    verify_mst(g);
    g.add_edge(2, 1, 5);
    verify_mst(g);
    CHECK(g.edge(0).weight == -99 && g.edge_count() == 4);
    Graph chain(100000);
    for (int i = 1; i < chain.vertex_count(); ++i) chain.add_edge(i - 1, i);
    for (auto solve : {prim, kruskal}) {
        CHECK_THROWS(solve(Graph(2, Direction::Directed)), std::invalid_argument);
        CHECK(solve(chain).value().weight == 99999);
    }
}

TEST(mst_signed_weight_boundaries) {
    constexpr auto lo = std::numeric_limits<Weight>::min();
    constexpr auto hi = std::numeric_limits<Weight>::max();
    for (auto solve : {prim, kruskal}) {
        Graph g(4, Direction::Undirected, WeightMode::Weighted);
        g.add_edge(0, 1, lo);
        g.add_edge(1, 2, -1);
        CHECK(!solve(g));
        g.add_edge(2, 3, hi);
        CHECK(solve(g).value().weight == -2);
        g.add_edge(2, 3, 0);
        CHECK_THROWS(solve(g), std::overflow_error);
        Graph h(3, Direction::Undirected, WeightMode::Weighted);
        h.add_edge(0, 1, hi);
        h.add_edge(1, 2, 1);
        CHECK_THROWS(solve(h), std::overflow_error);
    }
}
