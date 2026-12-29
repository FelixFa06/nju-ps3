#include "ps3/ps3.h"
#include "test.h"

#include <algorithm>
#include <limits>

using namespace ps3;

namespace {

// 独立枚举所有合法源汇割，不使用剩余网络。
Capacity min_cut(const Graph& g, unsigned sources, unsigned sinks) {
    Capacity best = std::numeric_limits<Capacity>::max();
    for (unsigned mask = 0; mask < (1u << g.vertex_count()); ++mask) {
        if ((mask & sources) != sources || (mask & sinks)) continue;
        Capacity cap = 0;
        for (auto [u, v, c] : g.edges()) {
            if ((mask >> u & 1) && !(mask >> v & 1)) cap += c;
        }
        best = std::min(best, cap);
    }
    return best;
}

void verify(const Graph& g, const MaxFlowResult& result, unsigned sources, unsigned sinks) {
    CHECK(result.value == min_cut(g, sources, sinks));
    CHECK(result.flow.size() == g.edges().size());
    CHECK(result.source_side.size() == static_cast<std::size_t>(g.vertex_count()));
    std::vector<Capacity> net(g.vertex_count());
    std::vector<EdgeId> cut;
    Capacity cap = 0, out = 0, in = 0;
    for (int i = 0; i < g.edge_count(); ++i) {
        const auto [u, v, c] = g.edge(i);
        const auto f = result.flow[i];
        CHECK(f >= 0 && f <= c);
        net[u] += f;
        net[v] -= f;
        if (result.source_side[u] && !result.source_side[v]) {
            cut.push_back(i);
            cap += c;
            CHECK(f == c);
        }
        if (!result.source_side[u] && result.source_side[v]) CHECK(f == 0);
    }
    for (int u = 0; u < g.vertex_count(); ++u) {
        if (sources >> u & 1) {
            CHECK(result.source_side[u] && net[u] >= 0);
            out += net[u];
        } else if (sinks >> u & 1) {
            CHECK(!result.source_side[u] && net[u] <= 0);
            in -= net[u];
        } else {
            CHECK(net[u] == 0);
        }
    }
    CHECK(cap == result.value && out == cap && in == cap);
    CHECK(cut_edges(g, result.source_side) == cut);
}

}  // namespace

TEST(flow_exhaustive) {
    // 四个顶点的 12 条可能弧。包括进入源、离开汇和方向相反的原弧。
    for (int mask = 0; mask < 4096; ++mask) {
        FlowNetwork net(4, 0, 3);
        int i = 0;
        for (int u = 0; u < 4; ++u) {
            for (int v = 0; v < 4; ++v) {
                if (u == v) continue;
                if (mask >> i & 1) net.add_arc(u, v, 1 + i % 3);
                ++i;
            }
        }
        for (auto solve : {ford_fulkerson, edmonds_karp, dinic}) {
            verify(net.graph(), solve(net), 1, 8);
        }
        const int sources[] = {0, 1}, sinks[] = {2, 3};
        verify(net.graph(), multi_source_max_flow(net.graph(), sources, sinks), 3, 12);
    }
}

TEST(flow_reverse_and_parallel) {
    // DFS 先走 0→1→2→3。第二次增广必须撤销中间的 1→2。
    FlowNetwork net(4, 0, 3);
    net.add_arc(0, 1, 1);
    net.add_arc(1, 2, 1);
    net.add_arc(2, 3, 1);
    net.add_arc(0, 2, 1);
    net.add_arc(1, 3, 1);
    CHECK(ford_fulkerson(net).flow == std::vector<Capacity>({1, 0, 1, 1, 1}));
    CHECK(net.add_arc(0, 1, 3) == 5);
    net.add_arc(1, 0, 2);
    net.add_arc(0, 0, 4);
    net.add_arc(1, 3, 0);
    net.add_arc(1, 3, 2);
    for (auto solve : {ford_fulkerson, edmonds_karp, dinic}) {
        verify(net.graph(), solve(net), 1, 8);
        net.set_terminals(3, 0);
        verify(net.graph(), solve(net), 8, 1);
        net.set_terminals(0, 3);
        CHECK(net.capacity(5) == 3);
    }
}

TEST(flow_validation) {
    CHECK_THROWS(FlowNetwork(2, 0, 2), std::out_of_range);
    CHECK_THROWS(FlowNetwork(2, 0, 0), std::invalid_argument);
    CHECK_THROWS(FlowNetwork(Graph(2, Direction::Directed), 0, 1), std::invalid_argument);
    CHECK_THROWS(FlowNetwork(Graph(2, Direction::Undirected, WeightMode::Weighted), 0, 1),
                 std::invalid_argument);
    FlowNetwork net(3, 0, 1);
    CHECK_THROWS(net.add_arc(0, 2, -1), std::invalid_argument);
    CHECK_THROWS(net.add_arc(0, 3, 1), std::out_of_range);
    CHECK_THROWS(net.set_terminals(2, -1), std::out_of_range);
    CHECK(net.source() == 0 && net.sink() == 1 && net.graph().edge_count() == 0);
    CHECK_THROWS(cut_edges(net.graph(), {}), std::invalid_argument);
    const int s[] = {0}, t[] = {1}, duplicate[] = {1, 1}, bad[] = {3};
    CHECK_THROWS(multi_source_max_flow(net.graph(), {}, t), std::invalid_argument);
    CHECK_THROWS(multi_source_max_flow(net.graph(), s, s), std::invalid_argument);
    CHECK_THROWS(multi_source_max_flow(net.graph(), s, duplicate), std::invalid_argument);
    CHECK_THROWS(multi_source_max_flow(net.graph(), s, bad), std::out_of_range);
}

TEST(flow_capacity_limits) {
    constexpr Capacity max = std::numeric_limits<Capacity>::max();
    FlowNetwork net(2, 0, 1);
    net.add_arc(0, 1, max);
    net.add_arc(1, 0, max);
    const int s[] = {0}, t[] = {1};
    for (auto solve : {ford_fulkerson, edmonds_karp, dinic}) CHECK(solve(net).value == max);
    const auto result = multi_source_max_flow(net.graph(), s, t);
    CHECK(result.value == max && result.source_side[0] && !result.source_side[1]);
    net.add_arc(0, 1, 1);
    for (auto solve : {ford_fulkerson, edmonds_karp, dinic}) {
        CHECK_THROWS(solve(net), std::overflow_error);
    }
    CHECK_THROWS(multi_source_max_flow(net.graph(), s, t), std::overflow_error);
}

TEST(flow_long_path) {
    const int n = 100000;
    FlowNetwork net(n, 0, n - 1);
    for (int u = 1; u < n; ++u) net.add_arc(u - 1, u, 7);
    for (auto solve : {ford_fulkerson, edmonds_karp, dinic}) CHECK(solve(net).value == 7);
}

TEST(flow_multiple_terminals) {
    // 两个源和两个汇之间还有中转点，原图同时包含进入源和离开汇的弧。
    Graph g(6, Direction::Directed, WeightMode::Weighted);
    for (int u : {0, 1}) {
        g.add_edge(u, 2, 5);
        g.add_edge(3, u + 4, 5);
        g.add_edge(u + 4, u, 5);
    }
    g.add_edge(2, 3, 8);
    const int sources[] = {0, 1}, sinks[] = {4, 5};
    const auto result = multi_source_max_flow(g, sources, sinks);
    CHECK(result.value == 8);
    verify(g, result, 3, 48);
}
