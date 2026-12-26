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
