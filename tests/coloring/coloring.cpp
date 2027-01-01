#include "ps3/ps3.h"
#include "test.h"

#include <algorithm>
#include <random>

using namespace ps3;
namespace {

void check_colors(const ColoringResult& r, int size) {
    CHECK(static_cast<int>(r.color.size()) == size);
    CHECK(r.color_count >= 0 && r.color_count <= size);
    std::vector<bool> seen(r.color_count + 1);
    for (int c : r.color) {
        CHECK(c >= 1 && c <= r.color_count);
        seen[c] = true;
    }
    CHECK(std::count(seen.begin(), seen.end(), true) == r.color_count);
}

void check_coloring(const Graph& g) {
    const int n = g.vertex_count(), m = g.edge_count();
    int delta = 0;
    for (int u = 0; u < n; ++u) delta = std::max(delta, static_cast<int>(g.degree(u)));
    auto check_edges = [&](const ColoringResult& r, bool optimal) {
        check_colors(r, m);
        CHECK(r.color_count >= delta);
        CHECK(r.color_count <= (optimal ? delta : delta + 1));
        std::vector<int> seen(r.color_count + 1, -1);
        for (int u = 0; u < n; ++u) {
            for (auto [v, id] : g.adj(u)) {
                CHECK(seen[r.color[id]] != u);
                seen[r.color[id]] = u;
            }
        }
    };
    if (is_bipartite(g)) check_edges(dcec(g), true);
    check_edges(misra_gries(g), false);
    const auto r = vertex_coloring(g);
    check_colors(r, n);
    CHECK(r.color_count <= delta + 1);
    for (auto [u, v, w] : g.edges()) CHECK(r.color[u] != r.color[v]);
}

}  // namespace

TEST(coloring_all_six_vertices) {
    for (int mask = 0; mask < (1 << 15); ++mask) {
        Graph g(6);
        int bit = 1;
        for (int u = 0; u < 6; ++u) {
            for (int v = 0; v < u; ++v, bit <<= 1) if (mask & bit) g.add_edge(u, v);
        }
        check_coloring(g);
    }
}

TEST(coloring_odd_degrees_and_fans) {
    // 乱序、换向输入，覆盖奇数最大度的多层分治以及双色路翻转。
    std::mt19937 rng(312);
    for (unsigned i = 0; i < 100; ++i) {
        std::vector<std::pair<int, int>> edges;
        for (int u = 0; u < 32; ++u) {
            for (int v = 0; v < u; ++v) {
                if (i % 2 && (u < 15) == (v < 15)) continue;
                if (rng() % 10 <= i % 10) edges.emplace_back(u, v);
            }
        }
        std::shuffle(edges.begin(), edges.end(), rng);
        Graph g(34);
        for (auto [u, v] : edges) {
            if (rng() % 2) std::swap(u, v);
            g.add_edge(u, v);
        }
        check_coloring(g);
    }
    Graph star(100000);
    for (int i = 1; i <= 1023; ++i) star.add_edge(0, i);
    CHECK(dcec(star).color_count == 1023);
}

TEST(coloring_inputs_and_order) {
    check_coloring(Graph(0));
    check_coloring(Graph(3));
    Graph g(5, Direction::Undirected, WeightMode::Weighted);
    g.add_edge(0, 2, -1);
    g.add_edge(1, 2, 0);
    g.add_edge(2, 3, 1);
    for (int i = 0; i < 2; ++i) {
        check_coloring(g);
        CHECK(vertex_coloring(g).color == std::vector<int>({2, 2, 1, 2, 1}));
    }
    CHECK(g.edge_count() == 3 && g.edge(0).weight == -1);
    g.add_edge(0, 1, 2);
    CHECK_THROWS(dcec(g), std::invalid_argument);
    Graph loop(1), parallel(2), directed(2, Direction::Directed);
    loop.add_edge(0, 0);
    parallel.add_edge(0, 1);
    parallel.add_edge(1, 0);
    for (const auto* invalid : {&directed, &loop, &parallel}) {
        CHECK_THROWS(dcec(*invalid), std::invalid_argument);
        CHECK_THROWS(misra_gries(*invalid), std::invalid_argument);
        CHECK_THROWS(vertex_coloring(*invalid), std::invalid_argument);
    }
}
