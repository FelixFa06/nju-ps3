#include "ps3/ps3.h"
#include "test.h"

#include <bit>
#include <random>

using namespace ps3;
namespace {

// 库拉托夫斯基定理。在 6 个顶点上，K₃,₃ 不能再细分，K₅ 至多细分一条边一次。
bool forbidden_on_six(const Graph& g) {
    bool adj[6][6]{};
    for (auto [u, v, w] : g.edges()) adj[u][v] = adj[v][u] = true;
    for (unsigned side = 1; side < 32; ++side) {
        if (std::popcount(side) != 3) continue;
        bool complete = true;
        for (int u = 0; u < 6; ++u) {
            for (int v = 0; v < u; ++v) {
                if (((side >> u) ^ (side >> v)) & 1) complete &= adj[u][v];
            }
        }
        if (complete) return true;
    }
    for (int x = 0; x < 6; ++x) {
        int missing = 0;
        for (int u = 0; u < 6; ++u) {
            for (int v = 0; v < u; ++v) {
                if (u == x || v == x || adj[u][v]) continue;
                missing += adj[u][x] && adj[x][v] ? 1 : 2;
            }
        }
        if (missing <= 1) return true;
    }
    return false;
}

}  // namespace

TEST(planarity_all_six_vertices) {
    for (int mask = 0; mask < (1 << 15); ++mask) {
        Graph g(6);
        int bit = 1;
        for (int u = 0; u < 6; ++u) {
            for (int v = 0; v < u; ++v, bit <<= 1) if (mask & bit) g.add_edge(u, v);
        }
        CHECK(is_planar(g) == !forbidden_on_six(g));
    }
}

TEST(planarity_triangulations) {
    // 在三角面中逐点插入，得到极大可平面图。再添加一条细分过的非边，
    // 使图不可平面，同时仍满足 m <= 3n-6，必须进入 DMP 判定。
    struct Triangle { int a, b, c; };
    std::mt19937 rng(313);
    for (int t = 0; t < 20; ++t) {
        Graph g(5);
        for (int u = 0; u < 5; ++u) {
            for (int v = 0; v < u; ++v) if (u != 4 || v != 3) g.add_edge(u, v);
        }
        std::vector<Triangle> faces{{0, 1, 3}, {1, 2, 3}, {2, 0, 3},
                                    {0, 1, 4}, {1, 2, 4}, {2, 0, 4}};
        while (g.vertex_count() < 40) {
            const int x = g.add_vertex();
            auto& face = faces[rng() % faces.size()];
            const auto [a, b, c] = face;
            for (int u : {a, b, c}) g.add_edge(x, u);
            face = {a, b, x};
            faces.push_back({b, c, x});
            faces.push_back({c, a, x});
        }
        CHECK(is_planar(g));
        const int x = g.add_vertex();
        g.add_edge(3, x);
        g.add_edge(x, 4);
        CHECK(!is_planar(g));
    }
}

TEST(planarity_blocks_and_inputs) {
    CHECK(is_planar(Graph(0)));
    Graph g(15, Direction::Undirected, WeightMode::Weighted);
    g.add_edge(0, 1, -1);
    g.add_edge(1, 2, 0);
    g.add_edge(2, 0, 1);
    g.add_edge(2, 3, 2);
    // 另一个分支中的彼得森图，删去两条辐条后仅剩两个圈和三条连接边。
    for (int i = 0; i < 5; ++i) {
        g.add_edge(4 + i, 4 + (i + 1) % 5, 1);
        g.add_edge(9 + i, 9 + (i + 2) % 5, 1);
        if (i < 3) g.add_edge(4 + i, 9 + i, 1);
    }
    CHECK(is_planar(g));
    g.add_edge(7, 12, 1);
    g.add_edge(8, 13, 1);
    CHECK(!is_planar(g));
    g.add_edge(3, 4, 1);
    CHECK(!is_planar(g));
    CHECK(g.edge(0).weight == -1);
    Graph loop(1), parallel(2);
    loop.add_edge(0, 0);
    parallel.add_edge(0, 1);
    parallel.add_edge(1, 0);
    CHECK_THROWS(is_planar(Graph(1, Direction::Directed)), std::invalid_argument);
    CHECK_THROWS(is_planar(loop), std::invalid_argument);
    CHECK_THROWS(is_planar(parallel), std::invalid_argument);
}
