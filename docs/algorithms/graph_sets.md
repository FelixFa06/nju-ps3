# 独立、覆盖和支配

[返回算法索引](../../README.md#算法索引) · [公共接口](../../include/ps3/graph_sets.h) · [源码](../../src/graph_sets/) · [测试](../../tests/graph_sets/) · [课程索引](../course.md)

示例从仓库根目录运行，通用边表和参数见[输入输出](../../README.md#输入输出)。

## 3-11 独立、覆盖和支配

[公共接口](../../include/ps3/graph_sets.h)按 CH 第 8 章处理**简单无向图**。输入为 `n m` 和 m 行 `u v`，加 `--weighted` 时改为 `u v w`，忽略权值。允许非连通图和孤立点。有向图、自环和重边均为非法输入，库抛出 `std::invalid_argument`，CLI 退出 1。六个接口都只读 `const ps3::Graph& g`，额外空间均为 O(n)，包含结果。

**输出**　第一行是所选集合的大小，第二行是对应的原边号或顶点编号，均从 0 开始。空集输出 `0` 和一个空行。零图的六个结果均为空集。只有 `edge-cover` 可能无解，有孤立点时只输出 `NO_SOLUTION`，退出 0。库返回 `std::vector<EdgeId>` 或 `std::vector<VertexId>`，边覆盖另包一层 `std::optional`，无解时为 `std::nullopt`。

**验收**　前两项返回精确最优值。后四项第一行是近似解的大小，可能与图的独立数、覆盖数或支配数不同。表中 Δ 为原图最大度，Hₖ = 1 + 1/2 + … + 1/k。最大化问题的近似因子 r 保证最优值 ≤ r × 返回值，最小化问题保证返回值 ≤ r × 最优值。

| 命令 | C++ 接口 | 目标与保证 | 最坏时间 |
| --- | --- | --- | --- |
| `edge-independent` | `ps3::edge_independent(g)` | 最大边独立集，精确 | O(n³) |
| `edge-cover` | `ps3::edge_cover(g)` | 最小边覆盖集，精确 | O(n³) |
| `edge-dominate` | `ps3::edge_dominate(g)` | 最小边支配集，2-近似 | O(n+m) |
| `vertex-independent` | `ps3::vertex_independent(g)` | 最大点独立集，Δ+1 近似 | O(n²+m) |
| `vertex-cover` | `ps3::vertex_cover(g)` | 最小点覆盖集，2-近似 | O(n+m) |
| `vertex-dominate` | `ps3::vertex_dominate(g)` | 最小点支配集，H₍Δ₊₁₎ 近似 | O(n²+m) |

### 边集算法

- **[边独立](../../src/graph_sets/edge_independent.cpp)**　要求所选边两两没有公共端点。直接复用 3-5 的 `blossom(g).edges`，沿用匹配的边号顺序。此处限制为简单图，因此花算法的 O(n³+nm) 可写为 O(n³)。
- **[边覆盖](../../src/graph_sets/edge_cover.cpp)（算法 8.1，练习 8.3）**　要求每个顶点至少关联一条所选边。先取最大匹配 M，再按顶点编号升序给每个未饱和点补上第一条关联边。两个未饱和点若相邻就还能扩大匹配，故补入的边互异。最终共选 n−|M| 条边，按定理 8.2 达到最优。
- **[边支配](../../src/graph_sets/edge_dominate.cpp)（算法 8.2，练习 8.4）**　按原边号从小到大扫描，遇到两个端点均未饱和的边就选入。所得极大匹配支配所有边，因为每条未选边都和某条已选边有公共端点。最优边支配集中的每条边至多支配两条匹配边，故近似因子为 2。

### 点集算法

- **[点独立](../../src/graph_sets/vertex_independent.cpp)（算法 8.3，练习 8.6）**　每轮取剩余图中的最小度点，删除它及其邻点，增量更新度数。后续选点与先前所选点均不相邻。每轮至多删除 Δ+1 个点，得到定理 8.18 的保证。
- **[点覆盖](../../src/graph_sets/vertex_cover.cpp)（算法 8.4，练习 8.7）**　依次输出 `edge_dominate` 所选边的两个端点，每条边内沿用输入顺序。由极大性可知每条原边都至少有一个端点入选。任意点覆盖至少要从每条匹配边取一个端点，本算法取两个。
- **[点支配](../../src/graph_sets/vertex_dominate.cpp)（练习 8.8）**　目标是让每个顶点入选或与入选点相邻。把每个顶点的闭邻域视为一个集合，每轮在全图中选择能新增支配最多顶点的点。每个点首次被支配时，将它和它的邻点的收益各减 1。把每轮代价 1 均摊给新增支配的点。任意一个最优闭邻域还剩 j 个点未被支配时，贪心至少能新增支配 j 个点，故该闭邻域的总分摊至多为 H₍Δ₊₁₎。

点独立与点支配均按选择顺序返回，同分取编号最小的点。每轮线性扫描选点，至多 n 轮，全部邻接表更新合计 O(n+m)，适合中小规模图。孤立点必定被这两类算法选中。

**与算法 8.5 的区别**　这里允许已被支配的顶点继续参与选择。例如两个中心相连且各有 k 个私有叶子（k ≥ 2），选第一个中心后，另一个中心虽已被支配，仍可一次支配其余 k 个叶子。最终只需选两个中心。

### 教材示例

[加油站选址图](../../examples/graph_sets.in)对应 CH 图 8.1(b)，顶点号、边号均减 1。

```bash
./run.sh edge-independent < examples/graph_sets.in
./run.sh edge-cover < examples/graph_sets.in
./run.sh edge-dominate < examples/graph_sets.in
./run.sh vertex-independent < examples/graph_sets.in
./run.sh vertex-cover < examples/graph_sets.in
./run.sh vertex-dominate < examples/graph_sets.in
```

| 命令 | 第一行 | 第二行 |
| --- | --- | --- |
| `edge-independent` | `5` | `0 3 7 13 14` |
| `edge-cover` | `6` | `0 3 7 13 14 15` |
| `edge-dominate` | `4` | `0 3 7 12` |
| `vertex-independent` | `5` | `8 9 10 0 3` |
| `vertex-cover` | `8` | `0 1 2 3 4 5 6 7` |
| `vertex-dominate` | `3` | `7 2 6` |

最大匹配与最小边覆盖的第二行各给出一种合法解。验证多解时检查编号、集合性质和目标值，近似算法按上表的保证验收。
