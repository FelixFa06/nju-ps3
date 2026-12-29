#include "ps3/ps3.h"
#include "test.h"

#include <algorithm>
#include <bit>

using namespace ps3;

namespace {

// 用位集合独立检查编号范围、重复元素和集合性质。
unsigned mask_of(const std::vector<int>& ids, int limit) {
    unsigned mask = 0;
    for (int id : ids) {
        CHECK(id >= 0 && id < limit);
        CHECK(!(mask & (1u << id)));
        mask |= 1u << id;
    }
    return mask;
}

unsigned endpoints(const Graph& g, unsigned edges) {
    unsigned vertices = 0;
    while (edges) {
        const auto& e = g.edge(std::countr_zero(edges));
        vertices |= (1u << e.u) | (1u << e.v);
        edges &= edges - 1;
    }
    return vertices;
}

bool covers(const Graph& g, unsigned vertices) {
    for (auto [u, v, w] : g.edges()) {
        if (!(vertices >> u & 1) && !(vertices >> v & 1)) return false;
    }
    return true;
}

bool dominates(const Graph& g, unsigned vertices) {
    unsigned reached = vertices;
    for (auto [u, v, w] : g.edges()) {
        if (vertices >> u & 1) reached |= 1u << v;
        if (vertices >> v & 1) reached |= 1u << u;
    }
    return std::popcount(reached) == g.vertex_count();
}

void verify_edges(const Graph& g) {
    const int n = g.vertex_count(), m = g.edge_count();
    const unsigned all = (1u << n) - 1;
    int independent = 0, cover = m + 1, dominate = m;
    for (unsigned mask = 0; mask < (1u << m); ++mask) {
        const int k = std::popcount(mask);
        const unsigned ends = endpoints(g, mask);
        if (std::popcount(ends) == 2 * k) independent = std::max(independent, k);
        if (ends == all) cover = std::min(cover, k);
        if (covers(g, ends)) dominate = std::min(dominate, k);
    }
    const unsigned matching = mask_of(edge_independent(g), m);
    CHECK(std::popcount(matching) == independent);
    CHECK(std::popcount(endpoints(g, matching)) == 2 * independent);
    const auto result = edge_cover(g);
    CHECK(result.has_value() == (cover <= m));
    if (result) {
        const unsigned edges = mask_of(*result, m);
        CHECK(endpoints(g, edges) == all);
        CHECK(std::popcount(edges) == cover);
        CHECK(cover + independent == n);
    }
    const unsigned greedy = mask_of(edge_dominate(g), m);
    CHECK(covers(g, endpoints(g, greedy)));
    CHECK(std::popcount(endpoints(g, greedy)) == 2 * std::popcount(greedy));
    CHECK(std::popcount(greedy) <= 2 * dominate);
}

void verify_vertices(const Graph& g) {
    const int n = g.vertex_count();
    const unsigned all = (1u << n) - 1;
    int cover = n, dominate = n, delta = 0;
    for (int u = 0; u < n; ++u) delta = std::max(delta, static_cast<int>(g.degree(u)));
    for (unsigned mask = 0; mask <= all; ++mask) {
        if (covers(g, mask)) cover = std::min(cover, std::popcount(mask));
        if (dominates(g, mask)) dominate = std::min(dominate, std::popcount(mask));
    }
    // 点独立集的补集是点覆盖。极大点独立集还支配全部顶点。
    const unsigned independent = mask_of(vertex_independent(g), n);
    CHECK(covers(g, all ^ independent) && dominates(g, independent));
    CHECK(n - cover <= (delta + 1) * std::popcount(independent));
    const unsigned vertices = mask_of(vertex_cover(g), n);
    CHECK(covers(g, vertices));
    CHECK(std::popcount(vertices) <= 2 * cover);
    const unsigned chosen = mask_of(vertex_dominate(g), n);
    double harmonic = 0;
    for (int i = 1; i <= delta + 1; ++i) harmonic += 1.0 / i;
    CHECK(dominates(g, chosen));
    CHECK(std::popcount(chosen) <= harmonic * dominate + 1e-10);
    const unsigned textbook = mask_of(vertex_dominate(g, true), n);
    CHECK(dominates(g, textbook) && covers(g, all ^ textbook));
}

}  // namespace

TEST(graph_sets_by_enumeration) {
    // 五个顶点的全部简单图，另查零图与单点图。
    for (int n : {0, 1, 5}) {
        const int count = 1 << (n * (n - 1) / 2);
        for (int mask = 0; mask < count; ++mask) {
            Graph g(n);
            int i = 0;
            for (int u = 0; u < n; ++u) {
                for (int v = 0; v < u; ++v) {
                    if (mask >> i++ & 1) g.add_edge(u, v);
                }
            }
            verify_edges(g);
            verify_vertices(g);
        }
    }
}
