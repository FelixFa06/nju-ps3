#include "ps3/coloring.h"
#include "ps3/matching.h"
#include "ps3/traversal.h"
#include "../core/validation.h"

#include <algorithm>
#include <numeric>
#include <utility>

namespace ps3 {
namespace {

// CH 9.2。两次 HK 分别饱和 X、Y 侧的所有最大度点。
std::vector<int> md_matching(const Graph& g, int delta) {
    const auto part = dfsbpt(g).value();
    const int n = g.vertex_count();
    auto match = [&](int side) {
        Graph sub(n);
        for (auto [u, v, w] : g.edges()) {
            const int a = part[u] == side ? u : v;
            if (static_cast<int>(g.degree(a)) == delta) sub.add_edge(u, v);
        }
        return hopcroft_karp(sub).mate;
    };
    auto first = match(0);
    const auto second = match(1);

    // 只翻转对称差中从 Y 侧漏掉的最大度点出发的交替路。
    // 路上每个 X 点仍被饱和，若终点在 Y 侧则它未被第二个匹配饱和，度必小于 Δ。
    for (int y = 0; y < n; ++y) {
        if (part[y] != 1 || first[y] != -1) continue;
        int v = y;
        while (v != -1 && second[v] != -1) {
            const int x = second[v], next = first[x];
            first[x] = v;
            first[v] = x;
            if (next != -1) first[next] = -1;
            v = next;
        }
    }
    return first;
}

// CH 9.3。先从奇度点出发，再处理剩余的偶闭迹。每条迹的边交替分给两边。
void euler_partition(const Graph& g, const std::vector<int>& ids, const std::vector<int>& mate,
                     std::vector<int>& left, std::vector<int>& right) {
    const int n = g.vertex_count();
    std::vector<int> degree(n);
    std::vector<std::size_t> next(n);
    std::vector<bool> used(g.edge_count());
    for (int u = 0; u < n; ++u) {
        degree[u] = static_cast<int>(g.degree(u)) - (mate[u] != -1);
    }
    auto walk = [&](int u) {
        bool odd = true;
        while (degree[u]) {
            auto [v, id] = g.adj(u)[next[u]++];
            if (used[id] || mate[u] == v) continue;
            used[id] = true;
            (odd ? left : right).push_back(ids[id]);
            odd = !odd;
            --degree[u];
            --degree[v];
            u = v;
        }
    };
    for (int u = 0; u < n; ++u) if (degree[u] % 2) walk(u);
    for (int u = 0; u < n; ++u) if (degree[u]) walk(u);
}

}  // namespace

ColoringResult dcec(const Graph& g) {
    detail::require_simple_undirected(g);
    if (!is_bipartite(g)) throw std::invalid_argument("DCEC 要求二分图");
    ColoringResult result{0, std::vector<int>(g.edge_count())};
    std::vector<int> local(g.vertex_count(), -1);
    // 待处理子图只存原边号。每次压紧非孤立点，避免小子图反复扫描全图。
    std::vector<std::vector<int>> pending(1);
    pending.back().resize(g.edge_count());
    std::iota(pending.back().begin(), pending.back().end(), 0);
    while (!pending.empty()) {
        auto ids = std::move(pending.back());
        pending.pop_back();
        if (ids.empty()) continue;
        Graph sub(0);
        int delta = 0;
        for (int id : ids) {
            const auto& e = g.edge(id);
            for (int u : {e.u, e.v}) {
                if (local[u] == -1) local[u] = sub.add_vertex();
            }
            sub.add_edge(local[e.u], local[e.v]);
            for (int u : {e.u, e.v}) {
                delta = std::max(delta, static_cast<int>(sub.degree(local[u])));
            }
        }
        for (int id : ids) {
            const auto& e = g.edge(id);
            local[e.u] = local[e.v] = -1;
        }
        if (delta == 1) {
            ++result.color_count;
            for (int id : ids) result.color[id] = result.color_count;
            continue;
        }
        std::vector<int> mate(sub.vertex_count(), -1);
        if (delta % 2) {
            mate = md_matching(sub, delta);
            ++result.color_count;
            for (int i = 0; i < sub.edge_count(); ++i) {
                const auto& e = sub.edge(i);
                if (mate[e.u] == e.v) result.color[ids[i]] = result.color_count;
            }
        }
        std::vector<int> left, right;
        euler_partition(sub, ids, mate, left, right);
        pending.push_back(std::move(right));
        pending.push_back(std::move(left));
    }
    return result;
}

}  // namespace ps3
