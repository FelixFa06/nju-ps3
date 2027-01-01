# 遍历、欧拉迹与邮递路线

[返回算法索引](../../README.md#算法索引) · [公共接口](../../include/ps3/traversal.h) · [源码](../../src/traversal/) · [测试](../../tests/traversal/) · [课程索引](../course.md)

示例从仓库根目录运行，通用边表和参数见[输入输出](../../README.md#输入输出)。

## 3-2 连通和遍历

本模块 3-2 和 3-3 的命令只接收**无向图**。除 `bfs` 和 `bfs-path` 只接收无权图外，均可加 `--weighted` 读取赋权边并忽略权值。所有算法均给出精确结果，只读原图，允许自环、重边、孤立点和多个连通分支。

以下示例共用 [traversal.in](../../examples/traversal.in)。顶点 0、1、2、3 构成一个四边形，边 0 连接 0 和 4，顶点 5 孤立。序列在一行内用单个空格分隔，空序列输出一个空行。顶点参数 `S`、`T` 是合法的十进制顶点编号。零图没有合法起点。

本表每项最坏时间为 O(n+m)，额外空间为 O(n)，包含库返回的结果。父顶点、分支号和距离等数组都按原顶点编号索引。

| 命令和必需参数 | C++ 接口 | 标准输出 |
| --- | --- | --- |
| `dfs --source S` | `dfs(g,S).order` | 从 S 出发的 DFS 访问序列，仅含可达顶点 |
| `bfs --source S` | `bfs(g,S).distance` | 逐行输出 `顶点编号 距离`，按编号升序，不可达为 `INF` |
| `bfs-path --source S --target T` | `bfs(g,S).path_to(T)` | 一条最短路的顶点序列，含两端。S=T 时仅输出 S，不可达为 `INF` |

**DFS（算法 2.1）**　每次从新根出发恰好访问其所在分支。全图版按顶点编号从小到大选取尚未访问的根，单源版只选 S。两者都按加边顺序扫描邻接表，用 `next[u]` 记住下次扫描的位置，沿父顶点回溯。`DFSResult` 提供 `order`、`parent`、`component` 和 `component_count`。根和未访问顶点的父顶点为 -1，已访问分支从 0 编号，未访问顶点的分支号为 -1。批量判断两点是否连通时，可先算一次 `dfs(g)`，再比较分支号。

```bash
./run.sh dfs -s 0 < examples/traversal.in                   # 0 4 1 2 3
```

**BFS（算法 2.3）**　按距离分层入队，首次发现时确定最短距离，以边数计。`BFSResult` 保存访问序列 `order`、可选距离 `distance`、父顶点 `parent` 和父边 `parent_edge`。起点和不可达点没有父顶点及父边，均记为 -1。不可达点的距离和路径均为 `std::nullopt`。有多条最短路时，按加边顺序保留首次到达的那条。已有结果上调用 `path_to(T)` 所需时间和额外空间与路径顶点数成正比，不可达时为 O(1)。

```bash
./run.sh bfs-path -s 4 -t 2 < examples/traversal.in # 4 0 1 2
./run.sh bfs-path -s 0 -t 5 < examples/traversal.in # INF
./run.sh bfs -s 0 < examples/traversal.in
```

最后一条命令的输出见 [traversal_bfs.out](../../examples/traversal_bfs.out)。

```text
0 0
1 1
2 2
3 1
4 1
5 INF
```

## 3-3 圈和遍历

### 树、森林和 DFSBpt

本表每项最坏时间为 O(n+m)，额外空间为 O(n)。

| 命令 | C++ 接口 | 标准输出 |
| --- | --- | --- |
| `is-tree` | `is_tree(g)` | 是否为树 |
| `is-forest` | `is_forest(g)` | 是否为森林 |
| `is-bipartite` | `is_bipartite(g)` | 是否为二分图 |
| `bipartition` | `dfsbpt(g)` | 分两行按编号升序输出 X、Y，无解为 `NO_SOLUTION` |

**树和森林（练习 3.8、3.9）**　每个分支至少有其顶点数减一条边。判断森林时，用 DFS 统计连通分支数 k，检查 m=n−k。判断树时，先检查 m=n−1，满足后再判断连通性。零图是森林，单个孤立点也是树。自环或两条平行边都会形成圈。

**DFSBpt（算法 3.1）**　复用 DFS 森林，每个根放入 X，子顶点放入父顶点的另一部分，最后检查所有边是否都跨越两部分。自环必然冲突，平行边不影响判定。成功时返回 `std::optional<std::vector<int>>` 中的分组数组，0 表示 X，1 表示 Y，失败返回 `std::nullopt`。孤立点在 X 中，零图的二划分为两个空行。

```bash
printf '3 2\n0 1\n1 2\n' | ./run.sh is-tree      # YES
printf '4 2\n0 1\n1 2\n' | ./run.sh is-forest    # YES
./run.sh is-bipartite < examples/traversal.in     # YES
./run.sh bipartition < examples/undirected.in     # NO_SOLUTION（有自环）
./run.sh bipartition < examples/traversal.in
```

最后一条命令输出以下二划分。

```text
0 2 5
1 3 4
```

### 欧拉迹和欧拉回路

| 命令 | C++ 接口 | 标准输出 | 最坏时间 | 额外空间 |
| --- | --- | --- | --- | --- |
| `has-euler-trail` | `has_euler_trail(g)` | 是否存在欧拉迹，含回路 | O(n+m) | O(n) |
| `has-euler-circuit` | `has_euler_circuit(g)` | 是否存在欧拉回路 | O(n+m) | O(n) |
| `fleury [--circuit]` | `fleury(g, require_circuit)` | 顶点、边号各一行，或 `NO_SOLUTION` | O(n+m(n+m)) | O(n+m) |
| `hierholzer [--circuit]` | `hierholzer(g, require_circuit)` | 同上 | O(n+m) | O(n+m) |

两种构造均返回 `std::optional<Trail>`。默认 `require_circuit=false`，加 `--circuit` 对应传入 `true`，仅接受闭迹。无解返回 `std::nullopt`。成功时第一行是 `vertices` 的 m+1 个顶点，第二行是 `edges` 的 m 个原边号。每个边号恰出现一次，第 i 条边连接相邻的第 i、i+1 个顶点。重边各有独立边号，自环只走一次。

- 有边时，先按度数选起点。恰有两个奇度顶点时从其中一个出发，得到开迹。没有奇度顶点时从非孤立点出发，得到回路。其他情况无解。再从起点做一次 DFS，必须能访问所有非孤立点。
- 零图没有起点，两项判定均为 `NO`。有顶点但无边时，两项均为 `YES`，构造返回顶点 0 和空边序列。
- **弗勒里算法（算法 3.2）** 只有一条边可走时直接走。若第一条候选边是自环，也可以直接走。其余情况下，在剩余图上用 DFSCV 检查第一条候选边，若为割边就走第二条。这样选是因为剩余欧拉迹从当前点出发，一旦跨过割边就无法返回，所以当前点至多关联一条割边。长链上全程无需判割边，最坏复杂度仍如表中所列。
- **希尔霍尔策算法（算法 3.3）** 用栈和每个顶点的邻接表游标，回溯时逆序记录顶点和入边，实现闭迹拼接。每个邻接项至多扫描一次，大图优先使用。

```bash
./run.sh has-euler-trail < examples/traversal.in      # YES
./run.sh has-euler-circuit < examples/traversal.in    # NO
./run.sh fleury --circuit < examples/traversal.in     # NO_SOLUTION
./run.sh fleury < examples/traversal.in
./run.sh hierholzer < examples/traversal.in
```

最后两条命令各输出一条欧拉迹。以下为一种合法解。若从 0 出发就走边 0 到 4，会提前走到尽头，因此先绕四边形再到 4。

```text
0 1 2 3 0 4
1 2 3 4 0
```

[回路用例](../../examples/circuit.in) 含两条平行边、一个自环和两个孤立点。

```bash
./run.sh hierholzer --circuit < examples/circuit.in
```

一种合法输出如下。验收时应检查相邻顶点、边号覆盖以及是否闭合，允许不同的合法顺序。

```text
1 2 1 1
0 1 2
```

## 3-8 赋权欧拉图

接受无向图，可加 `--weighted`，无权时每条边费用为 1。允许自环、重边。最小生成树见[独立模块](mst.md)。

### 中国邮递员问题

| 命令 | [C++ 接口](../../include/ps3/traversal.h) | 最坏时间 | 额外空间（含结果） |
| --- | --- | --- | --- |
| `edmonds-johnson [--weighted]` | `ps3::edmonds_johnson(g)` | O(n³+m) | O(n²+m) |

求经过每条边至少一次、最后回到起点的最短闭路线。只接受非负权。CH §6.3 讨论非空连通赋权图。库沿用 3-3 的约定，忽略孤立点，有边的分支超过一个时无解。零图无解，有顶点但没有边时返回代价 0、顶点 0 和空边序列。

返回 `std::optional<ps3::PostmanResult>`。成功时输出三行，依次为最小总权 `cost`、顶点序列 `vertices`、原边号序列 `edges`。首尾顶点相同。每个边号对应相邻两个顶点，允许重复出现，每次都计入权和。检查路线时须按边号区分平行边。

**[埃德蒙兹–约翰逊算法](../../src/traversal/edmonds_johnson.cpp)（CH 算法 6.4）**　重复一条路径只改变两个端点的度数奇偶性。把一条邮递路线中额外走过的边分解成路径和圈，奇度顶点恰好两两成为路径的端点。去掉圈、将各路径换成最短路都不会增加代价。因此原边权和加上奇度顶点间的最小配对代价就是最优值（CH 定理 6.4）。

1. 取全部 t 个奇度顶点。若 t 为 0，直接求欧拉回路，时间和空间均为 O(n+m)。
2. 复用 3-7 的 Floyd–Warshall，取奇度顶点之间的距离矩阵表示完全赋权图。按原顶点保留前驱边号。此步骤需要 O(n²) 空间和 O(n³+m) 时间，适合能容纳全点对矩阵的中小规模图。
3. 在完全图上求最小权完美匹配。每对沿 `parent_edge` 回溯，将最短路上的边复制到工作图。若选出的路径共享零权边，按经过次数复制，保持各点度数为偶数。
4. 复用 3-3 的 Hierholzer 求欧拉回路，将每条复制边的编号换回原边号。增广图的边数须能用 `int` 表示。

**教材补充**　[带权花算法](../../src/matching/weighted_blossom.cpp)专用于第 3 步的偶数阶非负权完全图，时间 O(t³)，空间 O(t²)。3-5 的 `blossom` 仍求最大基数匹配。带权版本从空匹配出发，沿松弛量为零的紧边扩展交错森林。同一棵树的两个偶点相遇时缩花，不同树的偶点相遇时增广。搜索停滞时调整对偶变量，使新边变紧或让对偶量降到零的奇花展开。用两倍的对偶量处理半整数，避免浮点比较。配对只在库内部使用，无需单独调用或安装第三方求解器。

[邮递路线用例](../../examples/postman.in)对应 CH 图 6.2、6.9 和 6.10，顶点编号减 1。原边权和为 34，奇度顶点为 0、4、5、7。配对 (0,5) 和 (4,7)，分别重复路径 `0–1–3–5` 和 `4–7`，额外代价为 4+2。

```bash
./run.sh edmonds-johnson -w < examples/postman.in
```

一种合法输出如下，原边号 0、3、6、9 各出现两次。

```text
40
0 1 3 4 0 2 4 6 7 3 5 7 4 7 8 5 3 1 0
0 3 5 2 1 4 8 12 7 6 10 9 9 13 11 6 3 0
```
