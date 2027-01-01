#include "common.h"
#include "../core/validation.h"
#include "ps3/properties.h"

#include <algorithm>
#include <numeric>
#include <queue>

namespace ps3 {

MatchingResult blossom(const Graph& g) {
    detail::require_undirected(g);
    if (has_self_loop(g)) throw std::invalid_argument("花算法不支持自环");
    const int n = g.vertex_count();
    std::vector<int> mate(n, INVALID_VERTEX);
    // 先做所有能直接完成的长度为 1 的增广，得到初始极大匹配。
    for (const auto& e : g.edges()) {
        if (mate[e.u] == INVALID_VERTEX && mate[e.v] == INVALID_VERTEX) {
            mate[e.u] = e.v;
            mate[e.v] = e.u;
        }
    }

    std::vector<int> base(n), parent(n);
    std::vector<bool> even(n), ancestor(n), in_flower(n);
    // 在收缩后的交错树上，每次跨过一条匹配边和一条非匹配边。
    // 两条偶长交错路最后的公共顶点就是花托。
    auto find_base = [&](int u, int v) {
        std::fill(ancestor.begin(), ancestor.end(), false);
        u = base[u];
        while (true) {
            ancestor[u] = true;
            if (mate[u] == INVALID_VERTEX) break;
            u = base[parent[mate[u]]];
        }
        v = base[v];
        while (!ancestor[v]) v = base[parent[mate[v]]];
        return v;
    };

    // 沿花的一侧走回花托，重定向前驱，使增广时能沿原图的边穿过花。
    auto mark_side = [&](int u, int v, int b) {
        while (base[u] != b) {
            in_flower[base[u]] = in_flower[base[mate[u]]] = true;
            parent[u] = v;
            v = mate[u];
            u = parent[v];
        }
    };

    for (int root = 0; root < n; ++root) {
        if (mate[root] != INVALID_VERTEX || g.degree(root) == 0) continue;
        std::iota(base.begin(), base.end(), 0);
        std::fill(parent.begin(), parent.end(), INVALID_VERTEX);
        std::fill(even.begin(), even.end(), false);
        std::queue<int> q;
        even[root] = true;
        q.push(root);
        while (!q.empty() && mate[root] == INVALID_VERTEX) {
            const int u = q.front();
            q.pop();
            for (auto [v, id] : g.adj(u)) {
                if (base[u] == base[v] || mate[u] == v) continue;
                if (even[v]) {
                    // 两个不同的偶点相遇。整朵花收缩为偶点，原来的奇点也能向外搜索。
                    const int b = find_base(u, v);
                    std::fill(in_flower.begin(), in_flower.end(), false);
                    mark_side(u, v, b);
                    mark_side(v, u, b);
                    for (int x = 0; x < n; ++x) {
                        if (!in_flower[base[x]]) continue;
                        base[x] = b;
                        if (!even[x]) {
                            even[x] = true;
                            q.push(x);
                        }
                    }
                } else if (parent[v] == INVALID_VERTEX) {
                    parent[v] = u;
                    if (mate[v] == INVALID_VERTEX) {
                        detail::augment(mate, parent, v);
                        break;
                    }
                    even[mate[v]] = true;
                    q.push(mate[v]);
                }
            }
        }
    }
    return detail::matching_result(g, std::move(mate));
}

}  // namespace ps3
