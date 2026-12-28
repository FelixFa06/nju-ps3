#include "ps3/ps3.h"
#include "test.h"

#include <limits>
#include <queue>
#include <tuple>

using namespace ps3;

namespace {

void verify(const Graph& g, Cost optimum) {
    const auto result = edmonds_johnson(g).value();
    CHECK(result.cost == optimum);
    CHECK(result.vertices.size() == result.edges.size() + 1);
    CHECK(result.vertices.front() == result.vertices.back());
    std::vector<bool> covered(g.edge_count());
    Cost sum = 0;
    for (std::size_t i = 0; i < result.edges.size(); ++i) {
        const auto id = result.edges[i];
        const auto& e = g.edge(id);
        covered[id] = true;
        const int a = result.vertices[i], b = result.vertices[i + 1];
        CHECK((e.u == a && e.v == b) || (e.v == a && e.u == b));
        sum += e.weight;
    }
    CHECK(sum == optimum);
    for (bool b : covered) CHECK(b);
}

// 直接搜索 (当前点, 走过的边集)，不使用配对或欧拉化。仅用于小图。
std::optional<Cost> shortest_walk(const Graph& g) {
    if (!g.edge_count()) return 0;
    const int start = g.edge(0).u;
    const int masks = 1 << g.edge_count();
    std::vector<std::vector<bool>> done(g.vertex_count(), std::vector<bool>(masks));
    using State = std::tuple<Cost, int, int>;
    std::priority_queue<State, std::vector<State>, std::greater<State>> queue;
    queue.emplace(0, start, 0);
    while (!queue.empty()) {
        const auto [d, u, mask] = queue.top();
        queue.pop();
        if (done[u][mask]) continue;
        done[u][mask] = true;
        if (u == start && mask == masks - 1) return d;
        for (auto [v, id] : g.adj(u)) {
            queue.emplace(d + g.edge(id).weight, v, mask | (1 << id));
        }
    }
    return std::nullopt;
}

}  // namespace

TEST(postman_all_four_vertex_graphs) {
    constexpr int weights[] = {0, 0, 1, 3};
    for (int code = 0; code < 4096; ++code) {
        Graph g(4, Direction::Undirected, WeightMode::Weighted);
        int x = code;
        for (int u = 0; u < 4; ++u) {
            for (int v = 0; v < u; ++v) {
                if (x % 4) g.add_edge(u, v, weights[x % 4]);
                x /= 4;
            }
        }
        const auto optimum = shortest_walk(g);
        if (optimum) verify(g, *optimum);
        else CHECK(!edmonds_johnson(g));
    }
}

TEST(postman_loops_parallel_and_empty) {
    CHECK(!edmonds_johnson(Graph(0)));
    verify(Graph(3), 0);
    Graph g(4, Direction::Undirected, WeightMode::Weighted);
    g.add_edge(1, 1, 2);
    g.add_edge(1, 2, 7);
    g.add_edge(2, 1, 0);
    g.add_edge(1, 2, 9);
    verify(g, 18);
    CHECK(g.edge_count() == 4 && g.degree(1) == 5);
    g.add_edge(1, 2, 1);
    verify(g, 19);
    g.add_edge(3, 3, 1);
    CHECK(!edmonds_johnson(g));
    g.add_edge(3, 0, -1);
    CHECK_THROWS(edmonds_johnson(g), std::invalid_argument);
    CHECK_THROWS(edmonds_johnson(Graph(1, Direction::Directed)), std::invalid_argument);
}

TEST(postman_many_odd_vertices_and_overflow) {
    Graph star(101);
    for (int i = 1; i <= 100; ++i) star.add_edge(0, i);
    verify(star, 200);
    Graph g(2, Direction::Undirected, WeightMode::Weighted);
    g.add_edge(0, 1, std::numeric_limits<Weight>::max());
    CHECK_THROWS(edmonds_johnson(g), std::overflow_error);
}
