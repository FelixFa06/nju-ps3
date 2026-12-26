#include "ps3/traversal.h"
#include "test.h"

using namespace ps3;

namespace {

void verify(const Graph& g, const Trail& trail, bool closed) {
    CHECK(trail.edges.size() == g.edges().size());
    CHECK(trail.vertices.size() == trail.edges.size() + 1);
    CHECK((trail.vertices.front() == trail.vertices.back()) == closed);
    CHECK(trail.vertices.front() >= 0 && trail.vertices.front() < g.vertex_count());
    std::vector<bool> seen(g.edge_count());
    for (std::size_t i = 0; i < trail.edges.size(); ++i) {
        const auto id = trail.edges[i];
        const auto& e = g.edge(id);
        CHECK(!seen[id]);
        seen[id] = true;
        const auto u = trail.vertices[i], v = trail.vertices[i + 1];
        CHECK((e.u == u && e.v == v) || (e.u == v && e.v == u));
    }
}

void check_euler(const Graph& g, bool exists, bool closed) {
    CHECK(has_euler_trail(g) == exists);
    CHECK(has_euler_circuit(g) == closed);
    for (auto solve : {fleury, hierholzer}) {
        for (bool circuit : {false, true}) {
            const auto result = solve(g, circuit);
            CHECK(result.has_value() == (circuit ? closed : exists));
            if (result) verify(g, *result, closed);
        }
    }
}

}  // namespace

TEST(euler_empty_and_disconnected) {
    check_euler(Graph(0), false, false);
    Graph g(5);
    check_euler(g, true, true);
    g.add_edge(1, 1);
    check_euler(g, true, true);
    g.add_edge(2, 3);
    check_euler(g, false, false);
    g.add_edge(3, 2);
    check_euler(g, false, false);
    g.add_edge(1, 2);
    check_euler(g, true, false);
}

TEST(euler_parallel_loops_and_odd_degrees) {
    // 0 是偶度点。应从 1 出发，先走自环，再走割边 1-0。
    Graph path(3);
    path.add_edge(1, 0);
    path.add_edge(0, 2);
    path.add_edge(1, 1);
    check_euler(path, true, false);

    Graph g(6, Direction::Undirected, WeightMode::Weighted);
    g.add_edge(1, 4, 0);
    g.add_edge(1, 2, 1);
    g.add_edge(2, 1, -1);
    g.add_edge(2, 2, 0);
    g.add_edge(1, 1, -8);
    check_euler(g, true, false);
    CHECK(g.edge_count() == 5 && g.degree(1) == 5 && g.edge(4).weight == -8);
    g.add_edge(2, 3, 1);
    check_euler(g, false, false);
    g.add_edge(1, 3, 1);
    g.add_edge(2, 4, 1);
    check_euler(g, true, true);
}

TEST(euler_recompute_bridges_after_removal) {
    // 两个三角形共用顶点 1。走完 0-1 后，1-2 变成割边，应先走第二个三角形。
    Graph g(5);
    g.add_edge(0, 1);
    g.add_edge(1, 2);
    g.add_edge(2, 0);
    g.add_edge(1, 3);
    g.add_edge(3, 4);
    g.add_edge(4, 1);
    check_euler(g, true, true);
    check_euler(g, true, true);
}
