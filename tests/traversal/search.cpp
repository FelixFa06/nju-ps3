#include "ps3/ps3.h"
#include "test.h"

using namespace ps3;

TEST(dfs_orders_and_components) {
    Graph g(6);
    g.add_edge(0, 3);
    g.add_edge(0, 2);
    g.add_edge(3, 2);
    g.add_edge(1, 5);
    const auto tree = dfs(g, 0);
    CHECK(tree.order == std::vector<int>({0, 3, 2}));
    CHECK(tree.parent[2] == 3 && tree.component[1] == -1);
    CHECK(tree.component_count == 1);
    const auto forest = dfs(g);
    CHECK(forest.order == std::vector<int>({0, 3, 2, 1, 5, 4}));
    CHECK(forest.component == std::vector<int>({0, 1, 0, 0, 2, 1}));
    CHECK(forest.component_count == 3);
    CHECK(!is_connected(g) && connected(g, 5, 1) && !connected(g, 0, 1));
    CHECK(connected(g, 4, 4));
    CHECK_THROWS(dfs(g, -1), std::out_of_range);
    CHECK_THROWS(connected(g, 2, 6), std::out_of_range);
    CHECK_THROWS(connected(g, 6, 1), std::out_of_range);
}

TEST(bfs_distances_and_predecessors) {
    Graph g(5);
    g.add_edge(2, 2);
    g.add_edge(2, 3);
    g.add_edge(2, 3);
    g.add_edge(2, 1);
    g.add_edge(1, 0);
    g.add_edge(3, 0);
    const auto result = bfs(g, 2);
    CHECK(result.order == std::vector<int>({2, 3, 1, 0}));
    CHECK(result.distance[0] == 2 && result.distance[2] == 0);
    CHECK(!result.distance[4] && !result.path_to(4));
    CHECK(result.parent[2] == INVALID_VERTEX && result.parent_edge[2] == INVALID_EDGE);
    CHECK(result.parent_edge[3] == 1);
    CHECK(result.path_to(2).value() == std::vector<int>({2}));
    CHECK(result.path_to(0).value() == std::vector<int>({2, 3, 0}));
    CHECK_THROWS(result.path_to(5), std::out_of_range);
    CHECK_THROWS(result.path_to(-1), std::out_of_range);
    CHECK_THROWS(bfs(g, 5), std::out_of_range);
    g.add_edge(2, 4);
    CHECK(!result.path_to(4) && bfs(g, 2).distance[4] == 1);
}

TEST(zero_graph_and_isolates) {
    Graph g(0);
    CHECK(dfs(g).order.empty() && !is_connected(g));
    CHECK(dfscv(g).cut_edges.empty() && dfscv(g).cut_vertices.empty());
    CHECK(!is_tree(g) && is_forest(g) && dfsbpt(g).value().empty());
    CHECK_THROWS(dfs(g, 0), std::out_of_range);
    CHECK_THROWS(bfs(g, 0), std::out_of_range);
    g.add_vertex();
    CHECK(is_connected(g) && is_tree(g) && is_forest(g));
    g.add_vertex();
    CHECK(!is_connected(g) && !is_tree(g) && is_forest(g));
    g.add_edge(0, 1);
    CHECK(is_tree(g));
    g.add_edge(1, 0);
    CHECK(!is_tree(g) && !is_forest(g) && is_bipartite(g));
    g.add_edge(0, 0);
    CHECK(!is_bipartite(g));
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

TEST(long_path) {
    constexpr int n = 100000;
    Graph g(n);
    for (int u = 1; u < n; ++u) g.add_edge(u - 1, u);
    const auto cuts = dfscv(g);
    CHECK(cuts.cut_vertices.size() == n - 2 && cuts.cut_edges.size() == n - 1);
    CHECK(is_tree(g) && is_bipartite(g));
    const auto search = bfs(g, n - 1);
    CHECK(search.distance[0] == n - 1);
    const auto path = search.path_to(0);
    CHECK(path && path->size() == n);
    for (int i = 0; i < n; ++i) CHECK((*path)[i] == n - 1 - i);
    // 每一步只有一条可走的边，无须反复求割边。
    CHECK(fleury(g).value().vertices.size() == n);
    CHECK(hierholzer(g).value().vertices.size() == n);
}

TEST(traversal_graph_types) {
    Graph d(2, Direction::Directed);
    d.add_edge(0, 1);
    CHECK_THROWS(dfs(d), std::invalid_argument);
    CHECK_THROWS(dfscv(d), std::invalid_argument);
    CHECK_THROWS(bfs(d, 0), std::invalid_argument);
    CHECK_THROWS(dfsbpt(d), std::invalid_argument);
    CHECK_THROWS(is_tree(d), std::invalid_argument);
    CHECK_THROWS(is_tree(Graph(3, Direction::Directed)), std::invalid_argument);
    CHECK_THROWS(is_forest(d), std::invalid_argument);
    CHECK_THROWS(fleury(d), std::invalid_argument);
    CHECK_THROWS(hierholzer(d), std::invalid_argument);
    Graph w(2, Direction::Undirected, WeightMode::Weighted);
    w.add_edge(1, 0, -5);
    CHECK(is_connected(w) && is_tree(w) && is_bipartite(w));
    CHECK(dfscv(w).cut_edges == std::vector<int>({0}));
    CHECK(has_euler_trail(w) && !has_euler_circuit(w));
    CHECK_THROWS(bfs(w, 0), std::invalid_argument);
}
