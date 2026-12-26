#include "common.h"
#include "ps3/traversal.h"

#include <algorithm>
#include <queue>
#include <stdexcept>

namespace ps3 {
namespace {

// 匈牙利算法从 X 正向找路，HKPaths 从 Y' 逆向找路，只走层号递减的边。
// 每次从 u 沿非匹配边到 v。若 v 已饱和，下一步只能走到 mate[v]。
void dfs_paths(const Graph& g, std::vector<int>& mate, const std::vector<int>& roots,
               const std::vector<int>& d = {}) {
    const int n = g.vertex_count();
    std::vector<int> parent(n), seen(n, -1);
    std::vector<std::size_t> next(n);
    for (int root : roots) {
        // 正向每个根独立搜索。逆向整轮共享标记，已用或已失败的点不用重试。
        const int mark = d.empty() ? root : 0;
        int u = root;
        next[u] = 0;
        while (true) {
            const auto adj = g.adj(u);
            if (next[u] == adj.size()) {
                if (u == root) break;
                u = parent[mate[u]];
                continue;
            }
            const int v = adj[next[u]++].to;
            if (mate[u] == v || seen[v] == mark) continue;
            if (!d.empty() && d[v] != d[u] - 1) continue;
            seen[v] = mark;
            parent[v] = u;
            if (mate[v] == INVALID_VERTEX) {
                detail::augment(mate, parent, v);
                break;
            }
            u = mate[v];
            next[u] = 0;
        }
    }
}

}  // namespace

MatchingResult hungarian(const Graph& g) {
    const auto part = dfsbpt(g);
    if (!part) throw std::invalid_argument("匈牙利算法要求二分图");
    std::vector<int> mate(g.vertex_count(), INVALID_VERTEX), roots;
    for (int u = 0; u < g.vertex_count(); ++u) {
        if ((*part)[u] == 0) roots.push_back(u);
    }
    // 依次加入 X 的顶点，每加入一个顶点，最大匹配数至多增加 1。
    dfs_paths(g, mate, roots);
    return detail::matching_result(g, std::move(mate));
}

MatchingResult hopcroft_karp(const Graph& g) {
    const auto part = dfsbpt(g);
    if (!part) throw std::invalid_argument("霍普克罗夫特-卡普算法要求二分图");
    const int n = g.vertex_count();
    std::vector<int> mate(n, INVALID_VERTEX), d(n);
    while (true) {
        // HKInit：从 X 中所有未饱和顶点同时出发。
        std::queue<int> q;
        std::fill(d.begin(), d.end(), -1);
        for (int x = 0; x < n; ++x) {
            if ((*part)[x] == 0 && mate[x] == INVALID_VERTEX) {
                d[x] = 0;
                q.push(x);
            }
        }
        // HKBFS：X 到 Y 走非匹配边，Y 到 X 走匹配边。收集最浅层的所有终点。
        std::vector<int> ends;
        while (!q.empty()) {
            const int u = q.front();
            q.pop();
            if (!ends.empty() && d[u] > d[ends.front()]) break;
            if ((*part)[u] == 1) {
                const int x = mate[u];
                if (x == INVALID_VERTEX) {
                    ends.push_back(u);
                } else {
                    d[x] = d[u] + 1;
                    q.push(x);
                }
            } else {
                for (auto [y, id] : g.adj(u)) {
                    if (mate[u] == y || d[y] != -1) continue;
                    d[y] = d[u] + 1;
                    q.push(y);
                }
            }
        }
        if (ends.empty()) break;
        dfs_paths(g, mate, ends, d);
    }
    return detail::matching_result(g, std::move(mate));
}

}  // namespace ps3
