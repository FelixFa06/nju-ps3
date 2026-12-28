#include "ps3/ps3.h"
#include "test.h"

using namespace ps3;

namespace {

// 逐点搜索，独立计算可达关系。
std::vector<bool> reachable(const Graph& g, int s) {
    std::vector<bool> seen(g.vertex_count());
    std::vector<int> queue{s};
    seen[s] = true;
    for (std::size_t i = 0; i < queue.size(); ++i) {
        for (auto e : g.out_adj(queue[i])) {
            if (!seen[e.to]) {
                seen[e.to] = true;
                queue.push_back(e.to);
            }
        }
    }
    return seen;
}

bool strongly_connected(const Graph& g) {
    for (int u = 0; u < g.vertex_count(); ++u) {
        for (bool b : reachable(g, u)) if (!b) return false;
    }
    return g.vertex_count() != 0;
}

void verify_scc(const Graph& g) {
    const auto result = dfsscc(g);
    std::vector<bool> used(g.vertex_count());
    std::vector<std::vector<bool>> reach;
    for (int s = 0; s < g.vertex_count(); ++s) reach.push_back(reachable(g, s));
    for (int id = 0; id < static_cast<int>(result.components.size()); ++id) {
        CHECK(!result.components[id].empty());
        for (auto v : result.components[id]) {
            CHECK(!used.at(v) && result.component.at(v) == id);
            used[v] = true;
        }
    }
    for (int u = 0; u < g.vertex_count(); ++u) {
        CHECK(used[u]);
        for (int v = 0; v < g.vertex_count(); ++v) {
            CHECK((result.component[u] == result.component[v]) == (reach[u][v] && reach[v][u]));
        }
    }
    CHECK(is_strongly_connected(g) == strongly_connected(g));
}

void verify_orientation(const Graph& g) {
    // 枚举每条边的两个方向，不使用割边判据。
    bool possible = false;
    for (int mask = 0; mask < (1 << g.edge_count()) && !possible; ++mask) {
        Graph d(g.vertex_count(), Direction::Directed);
        for (int id = 0; id < g.edge_count(); ++id) {
            const auto& e = g.edge(id);
            if (mask >> id & 1) d.add_edge(e.u, e.v);
            else d.add_edge(e.v, e.u);
        }
        possible = strongly_connected(d);
    }
    const auto d = strong_orientation(g);
    CHECK(d.has_value() == possible);
    CHECK(possible == (is_connected(g) && dfscv(g).cut_edges.empty()));
    if (!d) return;
    CHECK(d->vertex_count() == g.vertex_count() && d->edge_count() == g.edge_count());
    CHECK(d->is_directed() && d->is_weighted() == g.is_weighted());
    CHECK(strongly_connected(*d) && is_strongly_connected(*d));
    for (int i = 0; i < g.edge_count(); ++i) {
        const auto& a = d->edge(i);
        const auto& e = g.edge(i);
        CHECK(a.weight == e.weight);
        CHECK((a.u == e.u && a.v == e.v) || (a.u == e.v && a.v == e.u));
    }
}

}  // namespace

TEST(scc_all_four_vertex_digraphs) {
    for (int mask = 0; mask < 4096; ++mask) {
        Graph g(4, Direction::Directed);
        int i = 0;
        for (int u = 0; u < 4; ++u) {
            for (int v = 0; v < 4; ++v) {
                if (u != v && (mask >> i++ & 1)) g.add_edge(u, v);
            }
        }
        verify_scc(g);
    }
    verify_scc(Graph(0, Direction::Directed));
    Graph g(3, Direction::Directed, WeightMode::Weighted);
    g.add_edge(0, 0, -5);
    g.add_edge(1, 0, 3);
    g.add_edge(1, 0, -1);
    g.add_edge(2, 1, 0);
    g.add_edge(1, 2, 1);
    verify_scc(g);
    CHECK_THROWS(strong_orientation(g), std::invalid_argument);
    CHECK_THROWS(dfsscc(Graph(2)), std::invalid_argument);
    CHECK_THROWS(is_strongly_connected(Graph(2)), std::invalid_argument);
}

TEST(strong_orientation_small_graphs) {
    verify_orientation(Graph(0));
    verify_orientation(Graph(1));
    for (int mask = 0; mask < 1024; ++mask) {
        Graph g(5);
        int i = 0;
        for (int u = 0; u < 5; ++u) {
            for (int v = 0; v < u; ++v) {
                if (mask >> i++ & 1) g.add_edge(u, v);
            }
        }
        verify_orientation(g);
    }
    Graph g(2, Direction::Undirected, WeightMode::Weighted);
    g.add_edge(1, 0, -2);
    g.add_edge(1, 1, 0);
    verify_orientation(g);
    g.add_edge(1, 0, 7);
    verify_orientation(g);
    CHECK(!g.is_directed() && g.edge(0).u == 1);
}

TEST(strong_connectivity_long_path_and_cycle) {
    constexpr int n = 100000;
    Graph g(n), d(n, Direction::Directed);
    for (int i = 1; i < n; ++i) {
        g.add_edge(i - 1, i);
        d.add_edge(i - 1, i);
    }
    CHECK(!strong_orientation(g) && dfsscc(d).components.size() == n);
    g.add_edge(n - 1, 0);
    CHECK(is_strongly_connected(strong_orientation(g).value()));
}
