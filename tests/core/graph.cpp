#include "ps3/ps3.h"
#include "test.h"

#include <limits>

using namespace ps3;

TEST(empty_graph_and_isolates) {
    Graph g(0);
    CHECK(!g.is_directed() && !g.is_weighted());
    CHECK(g.vertex_count() == 0 && g.edge_count() == 0);
    CHECK(g.edges().empty() && is_simple(g));
    CHECK_THROWS(g.adj(0), std::out_of_range);
    CHECK(g.add_vertex() == 0);
    CHECK(g.add_vertex() == 1);
    CHECK(g.degree(0) == 0 && g.adj(1).empty());
    CHECK(is_simple(g));
}

TEST(undirected_parallel_edges_and_loop) {
    Graph g(3);
    CHECK(g.add_edge(0, 1) == 0);
    CHECK(g.add_edge(1, 0) == 1);
    CHECK(g.add_edge(1, 1) == 2);
    CHECK(g.edge_count() == 3 && g.edges().size() == 3);
    CHECK(g.edge(0).weight == 1);
    CHECK(g.edge(1).u == 1 && g.edge(1).v == 0);
    CHECK(g.degree(0) == 2 && g.degree(1) == 4 && g.degree(2) == 0);
    const auto a = g.adj(1);
    CHECK(a[0].id == 0 && a[0].to == 0);
    CHECK(a[1].id == 1 && a[1].to == 0);
    CHECK(a[2].id == 2 && a[2].to == 1);
    CHECK(a[3].id == 2 && a[3].to == 1);
    CHECK(has_parallel_edges(g) && has_self_loop(g) && !is_simple(g));
}

TEST(loop_multiplicity) {
    for (auto direction : {Direction::Undirected, Direction::Directed}) {
        Graph g(1, direction);
        g.add_edge(0, 0);
        CHECK(g.degree(0) == 2);
        CHECK(has_self_loop(g) && !has_parallel_edges(g) && !is_simple(g));
        g.add_edge(0, 0);
        CHECK(g.degree(0) == 4 && has_parallel_edges(g));
    }
}

TEST(directed_weighted_adjacency) {
    Graph g(2, Direction::Directed, WeightMode::Weighted);
    CHECK(g.is_directed() && g.is_weighted());
    CHECK(g.add_edge(0, 1, 0) == 0);
    CHECK(g.add_edge(1, 0, -7) == 1);
    CHECK(is_simple(g));
    CHECK(g.add_vertex() == 2);
    CHECK(g.in_adj(2).empty() && g.out_adj(2).empty());
    g.add_edge(1, 1, std::numeric_limits<Weight>::min());
    CHECK(!has_parallel_edges(g));
    g.add_edge(0, 1, std::numeric_limits<Weight>::max());
    CHECK(g.edge(0).weight == 0 && g.edge(1).weight == -7);
    CHECK(g.edge(2).weight == std::numeric_limits<Weight>::min());
    CHECK(g.edge(3).weight == std::numeric_limits<Weight>::max());
    CHECK(has_parallel_edges(g));
    CHECK(g.degree(1) == 5 && g.in_degree(1) == 3 && g.out_degree(1) == 2);
    CHECK(g.adj(1).data() == g.out_adj(1).data());
    CHECK(g.in_adj(1)[0].to == 0 && g.in_adj(1)[0].id == 0);
    CHECK(g.in_adj(1)[1].to == 1 && g.in_adj(1)[1].id == 2);
    CHECK(g.out_adj(1)[1].to == 1 && g.out_adj(1)[1].id == 2);
}

TEST(invalid_operations_preserve_numbering) {
    CHECK_THROWS(Graph(-1), std::invalid_argument);
    CHECK_THROWS(Graph(1, static_cast<Direction>(7)), std::invalid_argument);
    CHECK_THROWS(Graph(1, Direction::Directed, static_cast<WeightMode>(7)), std::invalid_argument);
    Graph g(2);
    CHECK_THROWS(g.add_edge(-1, 1), std::out_of_range);
    CHECK_THROWS(g.add_edge(0, 2), std::out_of_range);
    CHECK_THROWS(g.add_edge(0, 1, 1), std::invalid_argument);
    CHECK_THROWS(g.edge(INVALID_EDGE), std::out_of_range);
    CHECK_THROWS(g.edge(0), std::out_of_range);
    CHECK_THROWS(g.degree(-1), std::out_of_range);
    CHECK_THROWS(g.adj(2), std::out_of_range);
    CHECK_THROWS(g.out_degree(0), std::invalid_argument);
    CHECK_THROWS(g.in_degree(0), std::invalid_argument);
    CHECK_THROWS(g.out_adj(0), std::invalid_argument);
    CHECK_THROWS(g.in_adj(0), std::invalid_argument);
    CHECK(g.degree(0) == 0 && g.degree(1) == 0);
    CHECK(g.add_edge(0, 1) == 0);
    Graph d(1, Direction::Directed, WeightMode::Weighted);
    CHECK_THROWS(d.add_edge(0, 0), std::invalid_argument);
    CHECK_THROWS(d.in_adj(1), std::out_of_range);
    CHECK_THROWS(d.out_adj(INVALID_VERTEX), std::out_of_range);
    CHECK(d.add_edge(0, 0, -1) == 0);
}

TEST(growth_and_independent_calls) {
    Graph g(1, Direction::Undirected, WeightMode::Weighted);
    for (int i = 1; i <= 1000; ++i) {
        CHECK(g.add_vertex() == i);
        CHECK(g.add_edge(i, 0, i) == i - 1);
    }
    CHECK(g.degree(0) == 1000 && g.adj(0)[999].to == 1000);
    CHECK(g.edge(0).weight == 1 && g.edge(999).weight == 1000);
    Graph other = g;
    other.add_edge(0, 1, -1);
    CHECK(is_simple(g) && !is_simple(other) && is_simple(g));
    CHECK(g.edge_count() == 1000 && other.edge_count() == 1001);
}
