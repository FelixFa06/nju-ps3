#include "weighted_blossom.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <queue>
#include <stdexcept>
#include <utility>

namespace ps3::detail {
namespace {

using Wide = __int128_t;

struct Link {
    int u = -1, v = -1;  // 收缩前的两个原顶点，分别属于行和列所代表的花。
};

enum Label { Unseen, Even, Odd };

// 偶数阶非负权完全图的原始对偶带权花算法。
// 0..n-1 为原顶点，n..2n-1 为可复用的花编号，-1 表示空。
class WeightedBlossom {
    const std::vector<std::vector<Distance>>& cost;
    const int n;
    std::vector<std::vector<Link>> edge;
    std::vector<std::vector<int>> cycle;  // 依次存花托及环上的子花，单点也视为子花。
    std::vector<std::vector<int>> child;  // child[b][u] 为花 b 中包含原顶点 u 的直接子花。
    std::vector<int> top;  // 当前所在的最外层花。顶层花满足 top[x] == x。
    std::vector<int> mate, parent;  // 分别记录匹配边、交错树父边在外部的原端点。
    std::vector<Wide> dual;
    std::vector<Label> label;
    std::vector<Link> best;  // 从偶点通向每朵顶层花的最小松弛边。
    std::queue<int> queue;

    // 只比较不同顶层花之间的边。对偶量放大两倍，零松弛量表示紧边。
    Wide slack(Link e) const {
        return 2 * Wide(cost[e.u][e.v]) - dual[e.u] - dual[e.v];
    }

    void consider(int x, Link e) {
        if (best[x].u == -1 || slack(e) < slack(best[x])) best[x] = e;
    }

    void reset_best(int x) {
        best[x] = {};
        for (int u = 0; u < n; ++u) {
            if (top[u] != x && label[top[u]] == Even) consider(x, edge[u][x]);
        }
    }

    void set_top(int x, int b) {
        top[x] = b;
        for (int y : cycle[x]) set_top(y, b);
    }

    void enqueue(int x) {
        if (x < n) queue.push(x);
        for (int y : cycle[x]) enqueue(y);
    }

    // 花托在环首。选定环的方向，使从花托到入口的交错路长度为偶数。
    int even_prefix(int b, int entry) {
        auto& ring = cycle[b];
        int i = static_cast<int>(std::find(ring.begin(), ring.end(), entry) - ring.begin());
        if (i % 2 == 0) return i;
        std::reverse(ring.begin() + 1, ring.end());
        return static_cast<int>(ring.size()) - i;
    }

    // 将 x 的对外匹配改为通向 y，沿入口逐层调整花内的配偶。
    void pair_to(int x, int y) {
        const auto [u, v] = edge[x][y];
        mate[x] = v;
        if (x < n) return;
        const int entry = child[x][u];
        const int end = even_prefix(x, entry);
        auto& ring = cycle[x];
        for (int i = 0; i < end; ++i) pair_to(ring[i], ring[i ^ 1]);
        pair_to(entry, y);
        std::rotate(ring.begin(), ring.begin() + end, ring.end());
    }

    void augment(int x, int y) {
        while (true) {
            const int next = mate[x] == -1 ? -1 : top[mate[x]];
            pair_to(x, y);
            if (next == -1) return;
            x = top[parent[next]];
            pair_to(next, x);
            y = next;
        }
    }

    int common_base(int x, int y) const {
        std::vector<bool> seen(2 * n);
        while (x != -1 || y != -1) {
            if (x != -1) {
                if (seen[x]) return x;
                seen[x] = true;
                x = mate[x] == -1 ? -1 : top[parent[top[mate[x]]]];
            }
            std::swap(x, y);
        }
        return -1;
    }

    void contract(int x, int y, int base) {
        int b = n;
        while (top[b] != -1) ++b;
        label[b] = Even;
        dual[b] = 0;
        mate[b] = mate[base];
        auto& ring = cycle[b];
        ring = {base};
        auto add_side = [&](int a) {
            while (a != base) {
                ring.push_back(a);
                const int odd = top[mate[a]];
                ring.push_back(odd);
                enqueue(odd);
                a = top[parent[odd]];
            }
        };
        add_side(x);
        std::reverse(ring.begin() + 1, ring.end());
        add_side(y);
        set_top(b, b);

        // 对每个外部点或子花，保留松弛量最小的原边。展开时仍能找到入口。
        std::fill(child[b].begin(), child[b].end(), -1);
        for (int a : ring) {
            if (a < n) {
                child[b][a] = a;
            } else {
                for (int u = 0; u < n; ++u) {
                    if (child[a][u] != -1) child[b][u] = a;
                }
            }
        }
        for (int z = 0; z < 2 * n; ++z) {
            if (top[z] == -1 || top[z] == b) continue;
            Link chosen;
            for (int a : ring) {
                const auto e = edge[a][z];
                if (chosen.u == -1 || slack(e) < slack(chosen)) chosen = e;
            }
            edge[b][z] = chosen;
            edge[z][b] = {chosen.v, chosen.u};
        }
        reset_best(b);
    }

    // 奇花的对偶量降为零，从父边入口还原交错树，其余子花暂时退出搜索。
    void expand(int b) {
        auto& ring = cycle[b];
        for (int x : ring) set_top(x, x);
        const int entry = child[b][edge[b][parent[b]].u];
        const int end = even_prefix(b, entry);
        for (int i = 0; i < end; i += 2) {
            const int x = ring[i], y = ring[i + 1];
            parent[x] = edge[y][x].u;
            label[x] = Odd;
            label[y] = Even;
            best[x] = {};
            reset_best(y);
            enqueue(y);
        }
        label[entry] = Odd;
        parent[entry] = parent[b];
        for (int i = end + 1; i < static_cast<int>(ring.size()); ++i) {
            label[ring[i]] = Unseen;
            reset_best(ring[i]);
        }
        top[b] = -1;
    }

    // 偶点沿紧边扩树。遇到另一偶点时，同树缩花，异树沿两侧增广。
    bool follow(Link e) {
        const int x = top[e.u], y = top[e.v];
        if (label[y] == Unseen) {
            parent[y] = e.u;
            label[y] = Odd;
            const int z = top[mate[y]];
            label[z] = Even;
            best[y] = best[z] = {};
            enqueue(z);
        } else if (label[y] == Even) {
            const int base = common_base(x, y);
            if (base == -1) {
                augment(x, y);
                augment(y, x);
                return true;
            }
            contract(x, y, base);
        }
        return false;
    }

    // 交错树停滞时，让一条新边变紧，或让一朵奇花可以展开。
    void adjust() {
        // 偶到未标记的边每次减少 step，偶到偶的边减少 2*step。
        Wide step = std::numeric_limits<Wide>::max();
        for (int x = 0; x < 2 * n; ++x) {
            if (top[x] != x) continue;
            if (label[x] == Odd) {
                if (x >= n) step = std::min(step, dual[x] / 2);
            } else if (best[x].u != -1) {
                const Wide d = slack(best[x]);
                step = std::min(step, label[x] == Even ? d / 2 : d);
            }
        }
        if (step == std::numeric_limits<Wide>::max()) {
            throw std::logic_error("完全图的交错森林中没有可调边");
        }
        for (int u = 0; u < n; ++u) {
            if (label[top[u]] == Even) dual[u] += step;
            if (label[top[u]] == Odd) dual[u] -= step;
        }
        for (int b = n; b < 2 * n; ++b) {
            if (top[b] != b) continue;
            if (label[b] == Even) dual[b] += 2 * step;
            if (label[b] == Odd) dual[b] -= 2 * step;
        }
    }

    void grow() {
        queue = {};
        std::fill(label.begin(), label.end(), Unseen);
        std::fill(best.begin(), best.end(), Link{});
        for (int x = 0; x < 2 * n; ++x) {
            if (top[x] == x && mate[x] == -1) {
                label[x] = Even;
                enqueue(x);
            }
        }
        while (true) {
            while (!queue.empty()) {
                const int u = queue.front();
                queue.pop();
                if (label[top[u]] != Even) continue;
                for (int v = 0; v < n; ++v) {
                    if (top[u] == top[v]) continue;
                    if (slack({u, v}) == 0) {
                        if (follow({u, v})) return;
                    } else {
                        consider(top[v], {u, v});
                    }
                }
            }
            adjust();
            for (int x = 0; x < 2 * n; ++x) {
                const auto e = best[x];
                if (top[x] == x && e.u != -1 && top[e.u] != x && slack(e) == 0) {
                    if (follow(e)) return;
                }
            }
            for (int b = n; b < 2 * n; ++b) {
                if (top[b] == b && label[b] == Odd && dual[b] == 0) expand(b);
            }
        }
    }

public:
    explicit WeightedBlossom(const std::vector<std::vector<Distance>>& costs)
        : cost(costs), n(static_cast<int>(cost.size())),
          edge(2 * n, std::vector<Link>(2 * n)), cycle(2 * n),
          child(2 * n, std::vector<int>(n, -1)), top(2 * n, -1), mate(2 * n, -1),
          parent(2 * n, -1), dual(2 * n), label(2 * n), best(2 * n) {
        for (int u = 0; u < n; ++u) {
            top[u] = u;
            for (int v = 0; v < n; ++v) edge[u][v] = {u, v};
        }
    }

    std::vector<int> solve() {
        for (int i = 0; i < n / 2; ++i) grow();
        mate.resize(n);
        return std::move(mate);
    }
};

}  // namespace

std::vector<int> minimum_weight_pairing(const std::vector<std::vector<Distance>>& cost) {
    if (cost.size() % 2 != 0) throw std::invalid_argument("奇数个顶点无法两两配对");
    if (cost.size() > std::numeric_limits<int>::max() / 2) {
        throw std::overflow_error("花的编号超出范围");
    }
    return WeightedBlossom(cost).solve();
}

}  // namespace ps3::detail
