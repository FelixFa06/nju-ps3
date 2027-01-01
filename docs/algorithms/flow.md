# 流网络与最大流

[返回算法索引](../../README.md#算法索引) · [公共接口](../../include/ps3/flow.h) · [源码](../../src/flow/) · [测试](../../tests/flow/) · [课程索引](../course.md)

示例从仓库根目录运行，通用边表和参数见[输入输出](../../README.md#输入输出)。

## 3-10 流网络和最大流

[流网络接口](../../include/ps3/flow.h)按 CH §7.5 定义流网络。下列命令均须指定 `--directed --weighted`，首行 `n m`，随后 m 行 `u v c`，表示从 u 到 v、容量为 c 的原弧。还须指定 `--source S --target T`，S、T 是两个不同的合法顶点。

- 容量使用非负整数 `ps3::Capacity`（`long long`）。允许零容量、平行弧、互为反向的原弧、孤立点、进入源和离开汇的弧。自环流量为 0。算法精确求解，不修改原图。
- 最大流命令输出两行，第一行是最大流值 F，第二行按原弧编号从 0 到 m−1 输出 m 个流量。无弧时第二行为空。源汇不可达时 F 为 0，零流也是合法答案。
- 负容量、图类型不符、源汇相同等前提错误抛出 `std::invalid_argument`，越界编号抛出 `std::out_of_range`，CLI 均退出 1。流值超出 `Capacity` 或归约后图的规模超出 `int` 时抛出 `std::overflow_error`，退出 2。

### 单源单汇

各算法额外空间均为 O(n+m)，含结果。下表给出 m ≥ 1 的最坏时间，m = 0 时为 O(n)。N 表示下文构造的流网络。

| 命令 | 库接口 | 时间 | 选路方式 |
| --- | --- | --- | --- |
| `ford-fulkerson` | `ps3::ford_fulkerson(N)` | O((n+m)(F+1)) | DFS，适合流值较小的整数网络 |
| `edmonds-karp` | `ps3::edmonds_karp(N)` | O(nm²) | BFS，每次增广一条最短路 |
| `dinic` | `ps3::dinic(N)` | O(n²m) | 分层网络和阻塞流，推荐用于归约 |
| `min-cut` | `ps3::dinic(N)` 后用 `ps3::cut_edges(N.graph(), result.source_side)` | O(n²m)，已有结果时提取割只需 O(n+m) | 输出最小源汇割 |

**库用法**　用 `ps3::FlowNetwork N(n, s, t)` 建空网络，逐条调用 `N.add_arc(u, v, c)` 得到原弧号。也可用 `ps3::FlowNetwork N(g, s, t)` 从已有赋权有向图构造。用 `N.graph()`、`N.capacity(id)`、`N.source()`、`N.sink()` 查询结构，`N.set_terminals(s, t)` 可更换端点。每次求解从零流开始，返回 `ps3::MaxFlowResult`，含流值 `value`、逐弧流量 `flow` 和最小割源侧标记 `source_side`。

**[剩余网络](../../src/flow/residual_network.cpp)**　原弧 i 有两条配对的剩余弧。正向容量为 cᵢ−fᵢ，反向容量为 fᵢ，分别表示还能增加和撤销的流量。搜索只走正剩余容量的弧。按路径最小剩余容量 Δ 增广，经过的弧减 Δ，其配对弧加 Δ，因此各弧满足容量约束，路径内部点的净流量保持为 0。教材按端点合并剩余容量，库按原弧号分开保留，同方向求和与 CH 式 (7.11) 一致。

- **[Ford–Fulkerson](../../src/flow/ford_fulkerson.cpp)（算法 7.4、练习 7.23）**　迭代 DFS 找到任意增广路。整数容量保证每次至少增加 1，最坏耗时依赖流值。
- **[Edmonds–Karp](../../src/flow/edmonds_karp.cpp)（补充）**　每次沿弧数最少的增广路推流。源到各点的剩余距离不会缩短，同一剩余弧再次成为瓶颈时，其弧尾距离至少增加 2。
- **[Dinic](../../src/flow/dinic.cpp)（补充）**　BFS 分层，迭代 DFS 只走通往下一层的弧。同一轮用当前弧游标跳过已耗尽或无法到达汇的分支，直到形成阻塞流。此后若还有增广路，最短长度严格增加。

[输油网络](../../examples/flow.in)对应 CH 图 7.6(b)，源、汇分别为 0、5。三条命令均得到最大流值 5。

```bash
./run.sh ford-fulkerson -dw -s 0 -t 5 < examples/flow.in
./run.sh edmonds-karp -dw -s 0 -t 5 < examples/flow.in
./run.sh dinic -dw -s 0 -t 5 < examples/flow.in
```

一种合法输出如下。多解时应验证每条弧的流量在 [0,c] 内，中间点流入等于流出，源净流出和汇净流入均等于 F，且 F 等于最小割容量。

```text
5
2 3 0 1 3 0 2 0 3 2
```

### 最小源汇割

按定理 7.6、7.7，最后一次搜索无法到达汇时，从源可达的顶点形成 S，其余顶点形成 T。从 S 到 T 的弧都满流，反方向的原弧都为零流，所以割容量等于流值。命令按行输出割容量、S 中的顶点、从 S 指向 T 的原弧号（含零容量弧）。两个编号序列均升序，空序列输出空行。

```bash
./run.sh min-cut -dw -s 0 -t 5 < examples/flow.in
```

```text
5
0 1 3
4 6
```

### 最大流的应用

练习 7.18、7.20、7.21 的接口见[边连通度与点连通度](connectivity.md#边连通度与点连通度)和[二分图最大匹配](matching.md#二分图最大匹配)。练习 7.22 也可直接用 Dinic 建模。源到部门的容量为可抽调总人数，部门到语言的容量为对应可用人数，语言到汇的容量为需求。若最大流等于总需求，部门到语言的逐弧流量就是调配方案。
