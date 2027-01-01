#include "ps3/coloring.h"
#include "../core/validation.h"

#include <algorithm>

namespace ps3 {
namespace {

// 每个顶点的色表。非负项为关联边号，空闲色用 −(下标+1) 编码。
// 用末元素填补删除位置，取色、占用和释放均为 O(1)。
struct Palette {
    std::vector<int> edge, free;

    explicit Palette(int k) : edge(k + 1ULL), free(k) {
        for (int i = 0; i < k; ++i) {
            free[i] = k - i;
            edge[k - i] = -i - 1;
        }
    }
    void release(int c) {
        edge[c] = -static_cast<int>(free.size()) - 1;
        free.push_back(c);
    }
    void take(int c, int id) {
        free[-edge[c] - 1] = free.back();
        edge[free.back()] = edge[c];
        free.pop_back();
        edge[c] = id;
    }
};

}  // namespace

ColoringResult misra_gries(const Graph& g) {
    detail::require_simple_undirected(g);
    const int n = g.vertex_count(), m = g.edge_count();
    ColoringResult result{0, std::vector<int>(m)};
    if (!m) return result;
    int k = 0;
    for (int u = 0; u < n; ++u) k = std::max(k, static_cast<int>(g.degree(u)) + 1);
    std::vector<Palette> table;
    table.reserve(n);
    for (int u = 0; u < n; ++u) table.emplace_back(g.degree(u) ? k : 0);
    auto paint = [&](int id, int c) {
        const auto& e = g.edge(id);
        for (int u : {e.u, e.v}) {
            if (result.color[id]) table[u].release(result.color[id]);
            if (c) table[u].take(c, id);
        }
        result.color[id] = c;
    };
    auto other = [&](int id, int u) {
        const auto& e = g.edge(id);
        return e.u == u ? e.v : e.u;
    };

    // CH 9.4。扇中保存辐条的边号。遇到共同缺色或重复辐条就能收尾。
    std::vector<int> position(k + 1ULL, -1), fan, path;
    for (int id = 0; id < m; ++id) {
        const auto& e = g.edge(id);
        const int u = e.u;
        fan.assign(1, id);
        std::fill(position.begin(), position.end(), -1);
        int b = table[e.v].free.back();
        while (table[u].edge[b] >= 0 && position[b] == -1) {
            position[b] = static_cast<int>(fan.size());
            fan.push_back(table[u].edge[b]);
            b = table[other(fan.back(), u)].free.back();
        }
        if (position[b] != -1) {
            // 翻转从 u 出发的 b、a 交替路。先清空再重染，避免临时颜色冲突。
            const int a = table[u].free.back();
            path.clear();
            int v = u, c = b;
            while (table[v].edge[c] >= 0) {
                const int next = table[v].edge[c];
                path.push_back(next);
                v = other(next, v);
                c = c == b ? a : b;
            }
            for (int edge : path) paint(edge, 0);
            c = a;
            for (int edge : path) {
                paint(edge, c);
                c = c == a ? b : a;
            }
            // 若路没到达重复辐条的前一个扇点，它仍缺 b，只需旋转此前缀。
            const int prefix = position[b];
            if (v != other(fan[prefix - 1], u)) fan.resize(prefix);
        }
        for (std::size_t i = 1; i < fan.size(); ++i) {
            const int c = result.color[fan[i]];
            paint(fan[i], 0);
            paint(fan[i - 1], c);
        }
        paint(fan.back(), b);
    }
    // 翻转可能使某个颜色消失，按实际使用情况连续编号。
    std::vector<int> label(k + 1ULL);
    for (int& c : result.color) {
        if (!label[c]) label[c] = ++result.color_count;
        c = label[c];
    }
    return result;
}

}  // namespace ps3
