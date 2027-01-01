#include "ps3/planarity.h"
#include "ps3/connectivity.h"
#include "../core/validation.h"

#include <algorithm>
#include <utility>

namespace ps3 {
namespace {

using Face = std::vector<int>;  // 按环绕顺序保存边界，首顶点不重复写。

// 非平凡块的最小度至少为 2。不沿来边折返，第一次重复顶点就得到一个圈。
Face initial_cycle(const Graph& g) {
    std::vector<int> pos(g.vertex_count(), -1), walk;
    int u = 0, prev = -1;
    while (pos[u] == -1) {
        pos[u] = static_cast<int>(walk.size());
        walk.push_back(u);
        const auto adj = g.adj(u);
        const int v = adj[0].to == prev ? adj[1].to : adj[0].to;
        prev = u;
        u = v;
    }
    return Face(walk.begin() + pos[u], walk.end());
}

struct Fragment {
    int first;  // 按边号扫描到的第一条关联 H 的边，未被分裂的片段保持不变。
    std::vector<int> fixed;
    std::vector<int> path;
};

// 片段或为弦，或为 G-V(H) 的一个分支连同它到 H 的边。
// 从第一个固定点进入分支，遇到不同的固定点就沿搜索树还原一条路。
std::vector<Fragment> fragments(const Graph& g, const std::vector<bool>& in,
                                const std::vector<bool>& used) {
    std::vector<Fragment> result;
    std::vector<int> parent(g.vertex_count(), -1), seen(g.vertex_count(), -1);
    for (int id = 0; id < g.edge_count(); ++id) {
        if (used[id]) continue;
        auto [a, b, w] = g.edge(id);
        if (!in[a]) std::swap(a, b);
        if (!in[a]) continue;
        if (in[b]) {
            result.push_back({id, {a, b}, {a, b}});
            continue;
        }
        if (parent[b] != -1) continue;
        Fragment f{id, {a}, {}};
        seen[a] = id;
        parent[b] = a;
        std::vector<int> stack{b};
        while (!stack.empty()) {
            const int u = stack.back();
            stack.pop_back();
            for (auto [v, edge] : g.adj(u)) {
                if (!in[v]) {
                    if (parent[v] != -1) continue;
                    parent[v] = u;
                    stack.push_back(v);
                } else if (seen[v] != id) {
                    seen[v] = id;
                    f.fixed.push_back(v);
                    if (!f.path.empty()) continue;
                    f.path.push_back(v);
                    for (int x = u; x != a; x = parent[x]) f.path.push_back(x);
                    f.path.push_back(a);
                }
            }
        }
        result.push_back(std::move(f));
    }
    return result;
}

bool dmp(const Graph& g) {
    const int n = g.vertex_count(), m = g.edge_count();
    if (m > 3LL * n - 6) return false;
    std::vector<bool> in(n), used(m);
    auto embed = [&](const std::vector<int>& path) {
        int prev = path.front();
        in[prev] = true;
        for (std::size_t i = 1; i < path.size(); ++i) {
            const int u = path[i];
            in[u] = true;
            for (auto [v, id] : g.adj(u)) if (v == prev) used[id] = true;
            prev = u;
        }
    };
    Face cycle = initial_cycle(g);
    std::vector<Face> faces{cycle, cycle};
    cycle.push_back(cycle.front());
    embed(cycle);

    // 每轮仅有一个旧面消失、两个新面出现。初始圈的内外两面都算新面。
    std::vector<int> count(m), change(n);
    constexpr int old = 1, left = 2, right = 4;
    for (int u : cycle) change[u] = left | right;
    while (true) {
        const auto parts = fragments(g, in, used);
        if (parts.empty()) return true;
        const Fragment* chosen = nullptr;
        for (const auto& f : parts) {
            int common = old | left | right;
            for (int u : f.fixed) common &= change[u];
            int& available = count[f.first];
            if (common & old) --available;
            if (common & left) ++available;
            if (common & right) ++available;
            if (available == 0) return false;
            if (!chosen || available == 1) chosen = &f;
        }
        // 仅为选中的片段找一个具体的面。所有面边界总长为 2|E(H)|。
        std::vector<bool> fixed(n);
        for (int u : chosen->fixed) fixed[u] = true;
        auto fits = [&](const Face& face) {
            std::size_t hits = 0;
            for (int u : face) hits += fixed[u];
            return hits == chosen->fixed.size();
        };
        auto& face = *std::find_if(faces.begin(), faces.end(), fits);
        const auto& path = chosen->path;
        // 分裂出来的每个子片段都接触路上的新顶点，只可能落在两个新面中。
        count[chosen->first] = 0;
        embed(path);
        std::fill(change.begin(), change.end(), 0);
        for (int u : face) change[u] = old;

        // 将面边界从路的起点展开，用边界的两段分别与这条路围成新面。
        std::rotate(face.begin(), std::find(face.begin(), face.end(), path.front()), face.end());
        const auto end = std::find(face.begin(), face.end(), path.back());
        Face a(face.begin(), end), b(path.begin(), path.end() - 1);
        a.insert(a.end(), path.rbegin(), path.rend() - 1);
        b.insert(b.end(), end, face.end());
        for (int u : a) change[u] |= left;
        for (int u : b) change[u] |= right;
        face = std::move(a);
        faces.push_back(std::move(b));
    }
}

}  // namespace

bool is_planar(const Graph& g) {
    detail::require_simple_undirected(g);
    const int n = g.vertex_count();
    if (n >= 3 && g.edge_count() > 3LL * n - 6) return false;
    std::vector<int> local(n);
    for (const auto& block : dfsblk(g)) {
        if (block.edges.size() <= 1) continue;
        Graph sub(0);
        for (int u : block.vertices) local[u] = sub.add_vertex();
        for (int id : block.edges) {
            const auto& e = g.edge(id);
            sub.add_edge(local[e.u], local[e.v]);
        }
        if (!dmp(sub)) return false;
    }
    return true;
}

}  // namespace ps3
