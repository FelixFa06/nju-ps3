#include "ps3/connectivity.h"
#include "test.h"

#include <algorithm>
#include <bit>

using namespace ps3;

namespace {

// 小图用位集表示顶点子集。检查删点后剩下的顶点是否仍互相可达。
bool connected_subset(const Graph& g, unsigned mask) {
    if (!mask) return true;
    unsigned seen = 0, pending = mask & -mask;
    while (pending) {
        const auto u = std::countr_zero(pending);
        seen |= 1u << u;
        for (auto [v, id] : g.adj(u)) pending |= 1u << v;
        pending &= mask & ~seen;
    }
    return seen == mask;
}

// 块必含两个端点都在其中的所有边。枚举连通且无割点的导出子图，保留极大者。
void check_blocks(const Graph& g) {
    std::vector<unsigned> maximal;
    for (unsigned mask = (1u << g.vertex_count()) - 1; mask; --mask) {
        if (std::any_of(maximal.begin(), maximal.end(), [mask](unsigned other) {
                return (mask & other) == mask;
            })) continue;
        if (!connected_subset(g, mask)) continue;
        bool has_cut = false;
        for (int u = 0; u < g.vertex_count(); ++u) {
            if (!connected_subset(g, mask & ~(1u << u))) has_cut = true;
        }
        if (!has_cut) maximal.push_back(mask);
    }

    for (const auto& block : dfsblk(g)) {
        unsigned mask = 0;
        for (auto u : block.vertices) {
            CHECK(u >= 0 && u < g.vertex_count());
            CHECK(!(mask & (1u << u)));
            mask |= 1u << u;
        }
        CHECK(std::erase(maximal, mask) == 1);
        std::vector<int> expected;
        for (int id = 0; id < g.edge_count(); ++id) {
            const auto& e = g.edge(id);
            if ((mask & (1u << e.u)) && (mask & (1u << e.v))) expected.push_back(id);
        }
        auto edges = block.edges;
        std::sort(edges.begin(), edges.end());
        CHECK(edges == expected);
    }
    CHECK(maximal.empty());
}

}  // namespace

TEST(blocks_by_definition) {
    // 每对端点至多一条边的五顶点图，以及至多两条边的四顶点无自环图。
    for (int n : {5, 4}) {
        const int radix = n == 5 ? 2 : 3;
        const int count = n == 5 ? 1024 : 729;
        for (int code = 0; code < count; ++code) {
            Graph g(n);
            int digits = code;
            for (int u = 0; u < n; ++u) {
                for (int v = 0; v < u; ++v) {
                    for (int i = 0; i < digits % radix; ++i) g.add_edge(u, v);
                    digits /= radix;
                }
            }
            check_blocks(g);
        }
    }
}
