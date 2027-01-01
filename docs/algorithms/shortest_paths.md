# 最短路

[返回算法索引](../../README.md#算法索引) · [公共接口](../../include/ps3/shortest_paths.h) · [源码](../../src/shortest_paths/) · [测试](../../tests/shortest_paths/) · [课程索引](../course.md)

示例从仓库根目录运行，通用边表和参数见[输入输出](../../README.md#输入输出)。

## 3-6 单源最短路

CH §6.1、TC 第 24 章。给定源点 S，求它到各顶点的最短距离。本节的三条命令都需要 `--source S`，可加 `--weighted` 读取 `u v w`，省略时每条边权为 1。默认无向，按弧方向行走须加 `--directed`。DAG 命令必须显式指定有向图。3-2 的 `bfs`、`bfs-path` 仍只接受无向无权图。

| 命令 | [C++ 接口](../../include/ps3/shortest_paths.h) | 适用条件 | 最坏时间 | 额外空间（含结果） |
| --- | --- | --- | --- | --- |
| `bellman-ford` | `ps3::bellman_ford(g,S)` | 允许负权，可检测从 S 可达的负圈 | O(n+nm) | O(n) |
| `dag-sssp` | `ps3::dag_sssp(g,S)` | 全图为有向无圈图（DAG），允许负权 | O(n+m) | O(n) |
| `dijkstra` | `ps3::dijkstra(g,S)` | 全图边权非负 | O((n+m) log(n+1)) | O(n) |

**输出和路径**　按编号升序每行输出 `顶点编号 距离`，不可达为 `INF`。DAG 和 Dijkstra 返回 `ps3::ShortestPaths`，Bellman–Ford 返回 `std::optional<ps3::ShortestPaths>`。若存在从 S 可达的负圈，后者返回 `std::nullopt`，命令只输出 `NEGATIVE_CYCLE`，不返回部分距离。其他分支的负圈不影响本次单源查询。

- `result.distance[v]` 为可选的 `Distance`，不可达时为空。`parent[v]`、`parent_edge[v]` 记录前驱和原边号，源点和不可达点均记为 -1。只在距离严格变小时更新，等长最短路任选其一。
- `result.path_to(v)` 用 O(路径顶点数) 时间和空间返回含两端的顶点序列，源点到自身只含源点，不可达返回 `std::nullopt`。源点或目标编号越界抛出 `std::out_of_range`，零图没有合法源点。图类型或边权违反前提抛出 `std::invalid_argument`。
- 3-6 和 3-7 都只读原图，允许平行边、孤立点和自环（DAG 除外）。无向边按两个方向松弛，负权无向边可反复往返使距离无下界，按负圈处理。内部用 GCC 的 128 位整数计算候选距离和重赋权，最终有限距离超出 `long long` 时抛出 `std::overflow_error`，命令退出码为 2。

**松弛顺序**　已知一条从 S 到 u 的路时，尝试用 `d[u] + w(u,v)` 改进 `d[v]`。每个有限估计都对应一条实际走法，因而不会低估最短距离。

- **Bellman–Ford（TC §24.1）** 每轮扫描全部边。第 i 轮结束时，凡有一条最短路至多用 i 条边的顶点，其距离已确定。无可达负圈时至多 n−1 轮即可，第 n 轮仍能改进则有可达负圈。整轮没有改进可提前结束。
- **DAG 最短路（TC §24.2）** 依次取入度为零的点并删除其出弧对入度的贡献。处理 u 时所有前驱都已处理，故只需松弛一次出弧。若处理不足 n 个点，全图有圈，即使圈不可达也报输入错误。
- **Dijkstra（TC §24.3）** 用有序集合维护待定顶点及其距离，改进时替换旧键。每次取距离最小的顶点，非负权保证经其他待定顶点绕行无法再缩短它的距离。

[示例图](../../examples/shortest_paths.in)中 `0 → 1` 有权 7 和 2 两条弧。取权 2 的弧，再走权 −3 和 0 的弧，得到 `0 → 1 → 2 → 3`，距离为 −1。以下两条命令输出相同。

```bash
./run.sh bellman-ford -s 0 -dw < examples/shortest_paths.in
./run.sh dag-sssp -s 0 -dw < examples/shortest_paths.in
```

```text
0 0
1 2
2 -1
3 -1
4 INF
```

Dijkstra 用非负权图演示。先发现的直达边权为 5，经顶点 1 松弛后到 2 的距离变为 2。

```bash
printf '3 3\n0 2 5\n0 1 2\n1 2 0\n' | ./run.sh dijkstra -s 0 -w
```

```text
0 0
1 2
2 2
```

## 3-7 多源最短路

周历中的多源最短路指 TC 第 25 章的**所有顶点对最短路**（APSP）。每一行保留一个源点的结果。两条命令都接受 `[--directed] [--weighted]`，输入沿用 3-6 的边表，无需指定源点。允许负权。

| 命令 | [C++ 接口](../../include/ps3/shortest_paths.h) | 适用场景 | 最坏时间 | 额外空间（含结果） |
| --- | --- | --- | --- | --- |
| `floyd-warshall` | `ps3::floyd_warshall(g)` | 稠密图 | O(n³+m) | O(n²) |
| `johnson` | `ps3::johnson(g)` | 稀疏图 | O(n(n+m) log(n+1)) | O(n²) |

两者返回 `std::optional<ps3::AllPairsShortestPaths>`。成功时 `AllPairsShortestPaths` 是按源点编号排列的 `std::vector<ShortestPaths>`。用 `rows->at(s).distance[t]` 取距离，`rows->at(s).path_to(t)` 还原路径。命令输出 n 行 n 列的距离矩阵，行是源点，列是终点，均从 0 开始。对角线为 0，不可达为 `INF`，零图返回空矩阵并输出零行。任意分支有负圈时返回 `std::nullopt`，只输出 `NEGATIVE_CYCLE`。

- **Floyd–Warshall（TC §25.2）** 初值取空路和直达边的最小值，保留负自环。按 k 从小到大允许顶点作为中间点。最短路若经过 k，可拆成两段中间点编号都小于 k 的最短路，所以用 `d[i][k] + d[k][j]` 更新 `d[i][j]`，前驱取自后一段。对角线一旦为负就发现负圈。
- **Johnson（TC §25.3）** 把所有顶点的初始距离设为 0，等价于从一个新源点沿零权弧到达全图。用 Bellman–Ford 求势 h。由 `h[v] ≤ h[u] + w(u,v)`，新权 `w′ = w + h[u] − h[v]` 非负。沿路相加时中间点的势相消，相同端点的路径长都改变同一个常数。逐点运行 Dijkstra，再用 `d = d′ − h[s] + h[t]` 还原距离。

```bash
./run.sh floyd-warshall -dw < examples/shortest_paths.in
./run.sh johnson -dw < examples/shortest_paths.in
```

两条命令的[预期输出](../../examples/shortest_paths.out)如下。第 0 行与 3-6 的单源结果一致。

```text
0 2 -1 -1 INF
INF 0 -3 -3 INF
INF INF 0 0 INF
INF INF INF 0 INF
INF INF INF INF 0
```

[另一个用例](../../examples/directed_weighted.in)中 `0 → 1 → 0` 总权为 −7，顶点 3 孤立。可以对照单源与全图的负圈判定范围。

```bash
./run.sh bellman-ford -dw -s 3 < examples/directed_weighted.in
./run.sh johnson -dw < examples/directed_weighted.in  # NEGATIVE_CYCLE
```

第一条命令输出如下。

```text
0 INF
1 INF
2 INF
3 0
```
