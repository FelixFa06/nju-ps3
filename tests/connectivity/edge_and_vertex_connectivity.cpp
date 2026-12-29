#include "ps3/ps3.h"
#include "test.h"

#include <algorithm>
#include <bit>

using namespace ps3;

namespace {

// 枚举删除集合，直接判断剩余图是否平凡或不连通。
int by_deletion(const Graph& g, bool vertices) {
    const int n = g.vertex_count();
    const int count = vertices ? n : g.edge_count();
    int best = count;
    for (unsigned mask = 0; mask < (1u << count); ++mask) {
        const int size = std::popcount(mask);
        if (size >= best) continue;
        unsigned left = (1u << n) - 1;
        if (vertices) left &= ~mask;
        if (std::popcount(left) > 1) {
            unsigned seen = 0, todo = left & -left;
            while (todo) {
                const int u = std::countr_zero(todo);
                todo &= todo - 1;
                seen |= 1u << u;
                for (auto [v, id] : g.adj(u)) {
                    if (!vertices && (mask >> id & 1)) continue;
                    todo |= (1u << v) & left & ~seen;
                }
            }
            if (seen == left) continue;
        }
        best = size;
    }
    return best;
}

}  // namespace

TEST(global_connectivity_by_deletion) {
    for (int n : {4, 5}) {
        const int radix = n == 4 ? 3 : 2;
        const int count = n == 4 ? 729 : 1024;
        for (int code = 0; code < count; ++code) {
            Graph g(n);
            int digits = code;
            for (int u = 0; u < n; ++u) {
                for (int v = 0; v < u; ++v) {
                    for (int i = 0; i < digits % radix; ++i) g.add_edge(u, v);
                    digits /= radix;
                }
            }
            CHECK(vertex_connectivity(g) == by_deletion(g, true));
            CHECK(edge_connectivity(g) == by_deletion(g, false));
        }
    }
}

TEST(global_connectivity_types) {
    for (auto solve : {edge_connectivity, vertex_connectivity}) {
        CHECK_THROWS(solve(Graph(0, Direction::Directed)), std::invalid_argument);
        CHECK(solve(Graph(0)) == 0);
        CHECK(solve(Graph(1)) == 0);
    }
    Graph g(2, Direction::Undirected, WeightMode::Weighted);
    g.add_edge(0, 0, 3);
    for (int i = 0; i < 4; ++i) g.add_edge(0, 1, -1);
    CHECK(edge_connectivity(g) == 4);
    CHECK(vertex_connectivity(g) == 1);
}

TEST(global_connectivity_higher_cuts) {
    // K(3,4) 的点、边连通度均为 3。
    Graph g(7);
    for (int u = 0; u < 3; ++u) {
        for (int v = 3; v < 7; ++v) g.add_edge(u, v);
    }
    CHECK(vertex_connectivity(g) == 3);
    CHECK(edge_connectivity(g) == 3);
}
