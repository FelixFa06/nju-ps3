#include "ps3/ps3.h"
#include "test.h"

#include <limits>

using namespace ps3;

TEST(shortest_paths_parallel_edges_and_repeated_calls) {
    Graph g(5, Direction::Directed, WeightMode::Weighted);
    g.add_edge(2, 3, 0);
    g.add_edge(1, 2, -3);
    g.add_edge(0, 1, 7);
    g.add_edge(0, 1, 2);
    g.add_edge(0, 2, 5);
    const auto result = dag_shortest_paths(g, 0);
    CHECK(result.distance[3] == -1 && !result.distance[4]);
    CHECK(result.parent_edge[1] == 3);
    CHECK(result.path_to(3).value() == std::vector<int>({0, 1, 2, 3}));
    CHECK_THROWS(result.path_to(-1), std::out_of_range);
    CHECK_THROWS(result.path_to(5), std::out_of_range);
    CHECK(bellman_ford(g, 0).value().distance == result.distance);
    for (auto method : {floyd_warshall, johnson}) {
        const auto rows = method(g).value();
        CHECK(rows[0].distance == result.distance && rows[0].parent_edge[1] == 3);
        CHECK(rows[0].path_to(3) == result.path_to(3));
        CHECK(!rows[4].path_to(0));
    }
    CHECK(g.edge(1).weight == -3 && g.edge_count() == 5);
    g.add_edge(0, 3, -5);
    CHECK(johnson(g).value()[0].distance[3] == -5 && result.distance[3] == -1);
}

TEST(shortest_paths_preconditions_and_cycles) {
    Graph g(0, Direction::Directed, WeightMode::Weighted);
    CHECK(floyd_warshall(g).value().empty() && johnson(g).value().empty());
    CHECK_THROWS(dijkstra(g, 0), std::out_of_range);
    CHECK_THROWS(bellman_ford(g, -1), std::out_of_range);
    CHECK_THROWS(dag_shortest_paths(g, 0), std::out_of_range);
    for (int i = 0; i < 3; ++i) g.add_vertex();
    g.add_edge(1, 1, std::numeric_limits<Weight>::min());
    CHECK_THROWS(dag_shortest_paths(g, 0), std::invalid_argument);
    CHECK_THROWS(dijkstra(g, 0), std::invalid_argument);
    CHECK(!bellman_ford(g, 0).value().distance[1]);
    CHECK(!bellman_ford(g, 1) && !floyd_warshall(g) && !johnson(g));

    Graph undirected(3, Direction::Undirected, WeightMode::Weighted);
    undirected.add_edge(1, 0, -1);
    CHECK_THROWS(dag_shortest_paths(undirected, 0), std::invalid_argument);
    CHECK(!bellman_ford(undirected, 0) && bellman_ford(undirected, 2));
    CHECK(!floyd_warshall(undirected) && !johnson(undirected));
}

TEST(shortest_paths_undirected_and_unit_weights) {
    Graph g(5);
    g.add_edge(1, 0);
    g.add_edge(1, 2);
    g.add_edge(1, 2);
    g.add_edge(3, 2);
    g.add_edge(2, 2);
    const auto floyd = floyd_warshall(g).value();
    const auto john = johnson(g).value();
    for (int s = 0; s < 5; ++s) {
        const auto expected = bfs(g, s);
        CHECK(bellman_ford(g, s).value().distance == expected.distance);
        CHECK(dijkstra(g, s).distance == expected.distance);
        CHECK(floyd[s].distance == expected.distance && john[s].distance == expected.distance);
        CHECK(john[s].path_to(0) == expected.path_to(0));
    }
}

TEST(shortest_paths_distance_limits) {
    constexpr auto lo = std::numeric_limits<Distance>::min();
    constexpr auto hi = std::numeric_limits<Distance>::max();
    Graph g(3, Direction::Directed, WeightMode::Weighted);
    g.add_edge(0, 1, hi);
    g.add_edge(1, 2, 1);
    CHECK_THROWS(bellman_ford(g, 0), std::overflow_error);
    CHECK_THROWS(dijkstra(g, 0), std::overflow_error);
    CHECK_THROWS(dag_shortest_paths(g, 0), std::overflow_error);
    CHECK_THROWS(floyd_warshall(g), std::overflow_error);
    CHECK_THROWS(johnson(g), std::overflow_error);

    // 较长的候选路溢出，实际最短距离仍可表示。
    g.add_edge(0, 2, hi);
    CHECK(dijkstra(g, 0).distance[2] == hi);
    CHECK(bellman_ford(g, 0).value().distance[2] == hi);
    CHECK(dag_shortest_paths(g, 0).distance[2] == hi);
    // h[2] 为 lo，重赋权后的 0 → 2 超过 long long。
    g.add_vertex();
    g.add_edge(3, 2, lo);
    for (auto method : {johnson, floyd_warshall}) {
        const auto rows = method(g).value();
        CHECK(rows[0].distance[2] == hi && rows[3].distance[2] == lo);
    }
    g.add_edge(1, 3, -1);
    CHECK_THROWS(bellman_ford(g, 1), std::overflow_error);
    CHECK_THROWS(dag_shortest_paths(g, 1), std::overflow_error);
    CHECK_THROWS(floyd_warshall(g), std::overflow_error);
    CHECK_THROWS(johnson(g), std::overflow_error);
}

TEST(shortest_paths_long_dag) {
    constexpr int n = 100000;
    Graph g(n, Direction::Directed);
    for (int u = 1; u < n; ++u) g.add_edge(u - 1, u);
    const auto row = dag_shortest_paths(g, 0);
    CHECK(row.distance.back() == n - 1);
    CHECK(row.path_to(n - 1).value().size() == n);
}
