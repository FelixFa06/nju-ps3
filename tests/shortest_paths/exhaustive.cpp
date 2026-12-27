#include "ps3/ps3.h"
#include "test.h"

using namespace ps3;

namespace {

// 按定义枚举从源点出发的所有简单路。遇到栈内顶点，用两段前缀之差求圈权。
struct Reference {
    std::optional<Distance> prefix[3];
    std::vector<std::optional<Distance>> best;
    bool cycle = false;
    bool negative_cycle = false;

    Reference() : best(3) {}

    void visit(const Graph& g, VertexId u, Distance cost) {
        if (prefix[u]) {
            cycle = true;
            if (cost < *prefix[u]) negative_cycle = true;
            return;
        }
        if (!best[u] || cost < *best[u]) best[u] = cost;
        prefix[u] = cost;
        for (auto [v, id] : g.adj(u)) visit(g, v, cost + g.edge(id).weight);
        prefix[u].reset();
    }
};

void verify(const Graph& g, VertexId source, const ShortestPaths& row, const Reference& ref) {
    CHECK(row.distance == ref.best);
    for (int t = 0; t < 3; ++t) {
        if (!ref.best[t] || source == t) {
            CHECK(row.parent[t] == INVALID_VERTEX && row.parent_edge[t] == INVALID_EDGE);
        }
        const auto path = row.path_to(t);
        CHECK(path.has_value() == ref.best[t].has_value());
        if (!path) continue;
        CHECK(!path->empty() && path->size() <= 3);
        CHECK(path->front() == source && path->back() == t);
        Distance cost = 0;
        for (std::size_t i = 1; i < path->size(); ++i) {
            const int v = (*path)[i];
            const auto e = g.edge(row.parent_edge[v]);
            CHECK(e.u == (*path)[i - 1] && e.v == v);
            cost += e.weight;
        }
        CHECK(cost == *ref.best[t]);
    }
}

}  // namespace

TEST(shortest_paths_all_three_vertex_digraphs) {
    // 6 条可能的弧，每条可缺失或取权 -1、0、2。
    constexpr int weights[] = {0, -1, 0, 2};
    for (int mask = 0; mask < 4096; ++mask) {
        Graph g(3, Direction::Directed, WeightMode::Weighted);
        int code = mask;
        bool nonnegative = true;
        for (int u = 0; u < 3; ++u) {
            for (int v = 0; v < 3; ++v) {
                if (u == v) continue;
                const int digit = code % 4;
                code /= 4;
                if (digit) g.add_edge(u, v, weights[digit]);
                if (weights[digit] < 0) nonnegative = false;
            }
        }
        Reference ref[3];
        bool cyclic = false, negative = false;
        for (int s = 0; s < 3; ++s) {
            ref[s].visit(g, s, 0);
            cyclic |= ref[s].cycle;
            negative |= ref[s].negative_cycle;
        }
        const auto floyd = floyd_warshall(g);
        const auto john = johnson(g);
        CHECK(floyd.has_value() == !negative && john.has_value() == !negative);
        for (int s = 0; s < 3; ++s) {
            const auto bellman = bellman_ford(g, s);
            CHECK(bellman.has_value() == !ref[s].negative_cycle);
            if (bellman) verify(g, s, *bellman, ref[s]);
            if (!cyclic) verify(g, s, dag_shortest_paths(g, s), ref[s]);
            if (nonnegative) verify(g, s, dijkstra(g, s), ref[s]);
            if (floyd) verify(g, s, floyd->at(s), ref[s]);
            if (john) verify(g, s, john->at(s), ref[s]);
        }
    }
}
