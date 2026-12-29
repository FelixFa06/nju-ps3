#include "ps3/ps3.h"
#include "test.h"

#include <algorithm>
#include <bit>

using namespace ps3;

namespace {

// 由原边号独立还原配偶，允许不同的最大匹配。
void check_matching(const Graph& g, const MatchingResult& result, int expected) {
    CHECK(result.size() == expected);
    CHECK(result.is_perfect() == (2 * expected == g.vertex_count()));
    std::vector<int> mate(g.vertex_count(), INVALID_VERTEX);
    int last = -1;
    for (int id : result.edges) {
        const auto [u, v, weight] = g.edge(id);
        CHECK(u != v && mate[u] == INVALID_VERTEX && mate[v] == INVALID_VERTEX);
        CHECK(last < std::min(u, v));
        last = std::min(u, v);
        mate[u] = v;
        mate[v] = u;
    }
    CHECK(result.mate == mate);
}

// 取剩余顶点中的第一个，枚举不匹配它或和任一剩余邻点配对。
int optimum(const Graph& g, unsigned mask) {
    if (!mask) return 0;
    const int u = std::countr_zero(mask);
    mask ^= 1u << u;
    int best = optimum(g, mask);
    for (auto [v, id] : g.adj(u)) {
        if (mask & (1u << v)) best = std::max(best, 1 + optimum(g, mask ^ (1u << v)));
    }
    return best;
}

}  // namespace

TEST(matching_by_definition) {
    // 穷举全部六顶点简单图和每对端点至多两条边的四顶点无自环图。
    for (int n : {6, 4}) {
        const int radix = n == 6 ? 2 : 3;
        const int count = n == 6 ? 32768 : 729;
        for (int code = 0; code < count; ++code) {
            Graph g(n);
            int digits = code;
            for (int u = 0; u < n; ++u) {
                for (int v = 0; v < u; ++v) {
                    for (int i = 0; i < digits % radix; ++i) g.add_edge(u, v);
                    digits /= radix;
                }
            }
            const int best = optimum(g, (1u << n) - 1);
            check_matching(g, blossom(g), best);
            if (is_bipartite(g)) {
                check_matching(g, hungarian(g), best);
                check_matching(g, hopcroft_karp(g), best);
                check_matching(g, flow_matching(g), best);
            }
        }
    }
}

TEST(matching_graph_types) {
    Graph loop(3), triangle(3);
    loop.add_edge(0, 1);
    loop.add_edge(2, 2);
    triangle.add_edge(0, 1);
    triangle.add_edge(1, 2);
    triangle.add_edge(2, 0);
    CHECK_THROWS(hungarian(triangle), std::invalid_argument);
    CHECK_THROWS(hopcroft_karp(triangle), std::invalid_argument);
    CHECK_THROWS(flow_matching(triangle), std::invalid_argument);
    check_matching(triangle, blossom(triangle), 1);

    Graph g(7, Direction::Undirected, WeightMode::Weighted);
    g.add_edge(3, 0, -2);
    g.add_edge(0, 3, 100);
    g.add_edge(1, 4, 0);
    g.add_edge(1, 5, -1);
    g.add_edge(2, 4, -1);
    for (auto solve : {hungarian, hopcroft_karp, flow_matching, blossom}) {
        CHECK_THROWS(solve(Graph(0, Direction::Directed)), std::invalid_argument);
        CHECK_THROWS(solve(loop), std::invalid_argument);
        for (int n : {0, 5}) check_matching(Graph(n), solve(Graph(n)), 0);
        for (int run = 0; run < 2; ++run) {
            auto result = solve(g);
            check_matching(g, result, 3);
            CHECK(result.edges.front() == 0);  // 取第一条平行边，忽略权值。
        }
    }
}

TEST(matching_long_augmenting_path) {
    // 先匹配 k-1 对，再从最后一个 X 顶点出发，唯一的增广路经过全部顶点。
    const int k = 50000;
    Graph g(2 * k);
    for (int i = 0; i < k - 1; ++i) g.add_edge(i, k + i);
    for (int i = 0; i < k - 1; ++i) g.add_edge(i, k + i + 1);
    g.add_edge(k - 1, k);
    for (auto solve : {hungarian, hopcroft_karp, flow_matching, blossom}) check_matching(g, solve(g), k);
}
