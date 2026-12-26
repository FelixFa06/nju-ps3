#include "ps3/connectivity.h"
#include "test.h"

using namespace ps3;

TEST(component_lists) {
    Graph g(6);
    g.add_edge(0, 3);
    g.add_edge(0, 2);
    g.add_edge(3, 2);
    g.add_edge(1, 5);
    CHECK(components(g) == std::vector<std::vector<int>>({{0, 3, 2}, {1, 5}, {4}}));
    CHECK(components(Graph(0)).empty());
    CHECK_THROWS(components(Graph(2, Direction::Directed)), std::invalid_argument);
}

TEST(cuts_in_multiple_components) {
    Graph g(8);
    g.add_edge(0, 1);
    g.add_edge(1, 2);
    g.add_edge(2, 1);
    g.add_edge(1, 1);
    g.add_edge(3, 4);
    g.add_edge(3, 5);
    g.add_edge(5, 6);
    const auto cuts = dfscv(g);
    CHECK(cuts.cut_vertices == std::vector<int>({1, 3, 5}));
    CHECK(cuts.cut_edges == std::vector<int>({0, 4, 6, 5}));
    CHECK(dfscv(g).cut_edges == cuts.cut_edges && g.edge_count() == 7);
}

TEST(blocks_root_with_one_or_two_children) {
    Graph g(5);
    g.add_edge(0, 1);
    g.add_edge(1, 2);
    g.add_edge(2, 0);
    const auto first = dfsblk(g);
    CHECK(first.size() == 3 && first[0].edges.size() == 3);
    CHECK(first[1].edges.empty() && first[2].edges.empty());
    CHECK(dfscv(g).cut_vertices.empty());

    // 两个三角形只共用根。没有割边，仍必须分成两个块。
    g.add_edge(0, 3);
    g.add_edge(3, 4);
    g.add_edge(4, 0);
    const auto second = dfsblk(g);
    CHECK(second.size() == 2);
    CHECK(second[0].edges.size() == 3 && second[1].edges.size() == 3);
    CHECK(dfscv(g).cut_vertices == std::vector<int>({0}));
    CHECK(dfscv(g).cut_edges.empty());
    CHECK(dfsblk(g).size() == 2 && g.edge_count() == 6);
}

TEST(blocks_graph_types) {
    CHECK(dfsblk(Graph(0)).empty());
    CHECK_THROWS(dfsblk(Graph(0, Direction::Directed)), std::invalid_argument);
    Graph g(3, Direction::Undirected, WeightMode::Weighted);
    g.add_edge(0, 1, 0);
    g.add_edge(1, 2, -2);
    g.add_edge(2, 1, 3);
    const auto blocks = dfsblk(g);
    CHECK(blocks.size() == 2);
    CHECK(blocks[0].edges == std::vector<int>({2, 1}));
    CHECK(blocks[1].edges == std::vector<int>({0}));
    g.add_edge(0, 0, 1);
    CHECK_THROWS(dfsblk(g), std::invalid_argument);
    CHECK(dfscv(g).cut_edges == std::vector<int>({0}));
}
