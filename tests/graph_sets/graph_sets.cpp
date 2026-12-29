#include "ps3/ps3.h"
#include "test.h"

using namespace ps3;

TEST(graph_sets_invalid_graphs) {
    Graph directed(2, Direction::Directed), loop(2), parallel(2);
    loop.add_edge(1, 1);
    parallel.add_edge(0, 1);
    parallel.add_edge(1, 0);
    for (const auto* g : {&directed, &loop, &parallel}) {
        CHECK_THROWS(edge_independent(*g), std::invalid_argument);
        CHECK_THROWS(edge_cover(*g), std::invalid_argument);
        CHECK_THROWS(edge_dominate(*g), std::invalid_argument);
        CHECK_THROWS(vertex_independent(*g), std::invalid_argument);
        CHECK_THROWS(vertex_cover(*g), std::invalid_argument);
        CHECK_THROWS(vertex_dominate(*g), std::invalid_argument);
        CHECK_THROWS(vertex_dominate(*g, true), std::invalid_argument);
    }
}

TEST(graph_sets_maximum_and_maximal) {
    // 四点路径先输入中间边。贪心只选一条，最大匹配必须选两端。
    Graph g(4, Direction::Undirected, WeightMode::Weighted);
    g.add_edge(1, 2, 100);
    g.add_edge(0, 1, -3);
    g.add_edge(2, 3, 0);
    for (int run = 0; run < 2; ++run) {
        CHECK(edge_independent(g) == std::vector<int>({1, 2}));
        CHECK(edge_cover(g) == std::vector<int>({1, 2}));
        CHECK(edge_dominate(g) == std::vector<int>({0}));
        CHECK(vertex_cover(g) == std::vector<int>({1, 2}));
        CHECK(vertex_independent(g) == std::vector<int>({0, 2}));
        CHECK(vertex_dominate(g) == std::vector<int>({1, 2}));
        CHECK(vertex_dominate(g, true) == std::vector<int>({1, 3}));
    }
    CHECK(g.edge_count() == 3 && g.edge(1).weight == -3);
    g.add_vertex();
    CHECK(!edge_cover(g));
    CHECK(vertex_independent(g) == std::vector<int>({4, 0, 2}));
}

TEST(graph_sets_double_star) {
    // 第一个中心选入后，另一个已被支配的中心仍能一次支配其所有叶子。
    Graph g(12);
    g.add_edge(0, 1);
    for (int u = 2; u < 7; ++u) {
        g.add_edge(0, u);
        g.add_edge(1, u + 5);
    }
    CHECK(vertex_dominate(g) == std::vector<int>({0, 1}));
    CHECK(vertex_dominate(g, true) == std::vector<int>({0, 7, 8, 9, 10, 11}));
}
