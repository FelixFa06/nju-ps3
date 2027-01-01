# 问题求解（三）· 图算法库

本项目是《问题求解（三）》课程大作业，使用 C++20 实现可复用的图算法库。可以在 C++ 中链接静态库，也可以用 `run.sh` 从标准输入传入一个测试用例。

按《2025级第三论域安排》[学习周历的图论板块](#复习索引)（3-1 至 3-13）组织复习和验收。CH 指程龚《图论与算法》（2024），TC 指《算法导论》（第 3 版）。下文 3-1 至 3-5、3-8 至 3-13 的算法、定理、图和练习编号均出自 CH。

**当前进度**　3-1 至 3-13 已接入 52 个命令。下表按算法记录交付范围，架构约定见[设计决议](docs/design.md)。

| 课程板块 | 已交付 | 范围说明 |
| --- | --- | --- |
| [3-1 图的基本概念](#3-1-图的基本概念) | Graph、度数、自环、重边、简单图 | 保留基础接口，暂不扩展图的集合运算 |
| [3-2 连通和遍历](#3-2-连通和遍历) | DFS、DFSCV、BFS | 包括连通分支、割边、最短路还原 |
| [3-3 圈和遍历](#3-3-圈和遍历) | DFSBpt、Fleury、Hierholzer、树和森林判定 | 暂不含哈密尔顿图求解和 TSP |
| [3-4 连通度](#3-4-连通度) | DFSBlk 求块、点连通度、边连通度 | 连通度通过 3-10 的 Dinic 计算。块-割点图（练习 4.3）暂未实现 |
| [3-5 匹配](#3-5-匹配) | 匈牙利算法、霍普克罗夫特-卡普算法、最大流归约、花算法 | 求最大匹配，直接由结果判断是否存在完美匹配 |
| [3-6 单源最短路](#3-6-单源最短路) | Bellman–Ford、DAG 最短路、Dijkstra | 求从一个源点到各顶点的距离，可还原路径 |
| [3-7 多源最短路](#3-7-多源最短路) | Floyd–Warshall、Johnson | 求所有有序顶点对的距离，可还原路径 |
| [3-8 最小生成树和赋权欧拉图](#3-8-最小生成树和赋权欧拉图) | Prim、Kruskal、Edmonds–Johnson | 含最优邮递路线及内部的带权花算法 |
| [3-9 有向图](#3-9-有向图) | 强连通定向、Tarjan（DFSSCC）、强连通判定 | 保留定向前的边号，输出可直接交给有向图命令 |
| [3-10 流网络和最大流](#3-10-流网络和最大流) | Ford–Fulkerson、Edmonds–Karp、Dinic、最小源汇割 | 支持非负整数容量，按原弧号返回流量 |
| [3-11 独立、覆盖和支配](#3-11-独立覆盖和支配) | 边独立、边覆盖、边支配、点独立、点覆盖、点支配 | 边独立和边覆盖精确求解，其余四项返回近似解 |
| [3-12 染色](#3-12-染色) | DCEC、Misra–Gries、贪心点染色 | 二分图边染色最优，一般图边染色与点染色至多 Δ+1 色 |
| [3-13 平面](#3-13-平面) | DMP 可平面性判定 | 通过块分解支持非连通图和含割点的简单图 |

## 快速运行

目标环境为 WSL Ubuntu 26.04，使用 GCC、GNU Make、GNU Binutils 和 Bash，命令行测试还使用 awk 和 diff。核心库无需第三方库，最短路、最小生成树和邮递路线用到 GCC 的 128 位整数扩展。若缺少工具，在 Ubuntu 下执行 `sudo apt update && sudo apt install build-essential git mawk diffutils`。

从仓库根目录运行以下命令。`run.sh` 会自动增量构建，可以直接用于验收。

```bash
./run.sh --list
./run.sh degrees < examples/undirected.in
```

第一条命令列出所有命令名，每行一个。第二条命令读取两条平行边 `(0,1)`、一个自环 `(1,1)` 和孤立点 2，输出应与 [undirected.out](examples/undirected.out) 一致。

```text
0 2
1 4
2 0
```

## 命令行接口

```bash
./run.sh --help
./run.sh degrees --help
```

通用格式为 `./run.sh <命令> [参数] < 文件`。也可使用管道。每次读取一个用例，参数可交换顺序，每个参数至多出现一次。

- 默认无向、无权。`--directed` 指定有向图，`--weighted` 指定赋权图，可用的开关以各命令的 `--help` 为准。
- 首行是非负十进制整数 `n m`，随后恰好 `m` 行边。无权边写 `u v`，赋权边写 `u v w`。字段用空白分隔，允许行尾和文件末尾空白。缺字段、多字段、边表中的空行、多余数据和越界整数均报错。
- 顶点从 0 到 `n-1`，边按输入顺序从 0 到 `m-1`。`n` 和 `m` 均不超过 `INT_MAX`，实际规模受可用内存限制。权值为有符号 `long long`，可为零或负数。允许自环、重边和孤立点。
- 优化问题的精确性和近似保证见各算法条目。判定输出 `YES` 或 `NO`。字段用单个空格分隔，每行以换行结束。

### 3-1 图的基本概念

以下四个命令均支持 `[--directed] [--weighted]`，两个开关可以组合。度数按顶点编号升序输出。零图 `0 0` 的度数输出为零行，两个存在性判定为 `NO`，简单图判定为 `YES`。

| 命令 | 库接口（`g` 为 `const ps3::Graph&`） | 输出 | 计算时间 | 额外空间 |
| --- | --- | --- | --- | --- |
| `degrees` | 逐点调用 `g.degree(u)`，有向图另取 `g.out_degree(u)`、`g.in_degree(u)` | 无向图为 `u 总度`，有向图为 `u 总度 出度 入度` | O(n) | O(1) |
| `has-self-loop` | `ps3::has_self_loop(g)` | 是否有自环 | O(m) | O(1) |
| `has-parallel-edges` | `ps3::has_parallel_edges(g)` | 是否有重边 | O(n+m) | O(n) |
| `is-simple` | `ps3::is_simple(g)` | 是否既无自环又无重边 | O(n+m) | O(n) |

表中为建图后的最坏复杂度，不含输出。读取普通边表并建图需要 O(n+m) 时间和空间。CLI 会在求解成功后一次写出结果，另需与输出长度成正比的缓冲空间。

**自定义用例**　有向图中两条反向弧相互独立。下面依次输出 `YES`、`YES`、`NO`、`YES`。

```bash
./run.sh has-self-loop < examples/undirected.in
./run.sh has-parallel-edges < examples/undirected.in
./run.sh is-simple < examples/undirected.in
printf '2 2\n0 1\n1 0\n' | ./run.sh is-simple --directed
```

**有向赋权图**　[输入文件](examples/directed_weighted.in) 含零权弧、负权弧、自环和孤立点。度数与权值无关。

```bash
./run.sh degrees --directed --weighted < examples/directed_weighted.in
```

预期输出见 [directed_weighted.out](examples/directed_weighted.out)。顶点 1 的自环同时贡献 1 个出度和 1 个入度。

```text
0 2 1 1
1 5 2 3
2 1 1 0
3 0 0 0
```

### 3-2 连通和遍历

[遍历接口](include/ps3/traversal.h)提供 DFS、BFS、树与森林判定、二划分以及欧拉迹判定和构造。[连通性接口](include/ps3/connectivity.h)提供连通性查询、DFSCV 和 DFSBlk。两者都在 `ps3` 命名空间中。旧代码只包含 `traversal.h` 也可继续调用原有连通性接口。

3-2 和 3-3 的命令只接收**无向图**。除 `bfs` 和 `shortest-path` 只接收无权图外，均可加 `--weighted` 读取赋权边并忽略权值。所有算法均给出精确结果，只读原图，允许自环、重边、孤立点和多个连通分支。

以下示例共用 [traversal.in](examples/traversal.in)。顶点 0、1、2、3 构成一个四边形，边 0 连接 0 和 4，顶点 5 孤立。序列在一行内用单个空格分隔，空序列输出一个空行。顶点参数 `S`、`T` 是合法的十进制顶点编号。零图没有合法起点。

#### DFS、DFSCV 和 BFS

本表每项最坏时间为 O(n+m)，额外空间为 O(n)，包含库返回的结果。父顶点、分支号和距离等数组都按原顶点编号索引。

| 命令和必需参数 | C++ 接口 | 标准输出 |
| --- | --- | --- |
| `dfs --source S` | `dfs(g,S).order` | 从 S 出发的 DFS 访问序列，仅含可达顶点 |
| `is-connected` | `is_connected(g)` | 全图是否连通，零图为 `NO` |
| `connected --source S --target T` | `connected(g,S,T)` | S、T 是否连通，S=T 时为 `YES` |
| `components` | `components(g)` | 每行一个连通分支，按 DFS 访问顺序输出其中的顶点，零图为零行 |
| `cut-vertices` | `dfscv(g).cut_vertices` | 割点编号，升序 |
| `cut-edges` | `dfscv(g).cut_edges` | 割边的原边号，按 DFS 回溯时发现的顺序 |
| `bfs --source S` | `bfs(g,S).distance` | 逐行输出 `顶点编号 距离`，按编号升序，不可达为 `INF` |
| `shortest-path --source S --target T` | `bfs(g,S).path_to(T)` | 一条最短路的顶点序列，含两端。S=T 时仅输出 S，不可达为 `INF` |

**DFS（算法 2.1）**　每次从新根出发恰好访问其所在分支。全图版按顶点编号从小到大选取尚未访问的根，单源版只选 S。两者都按加边顺序扫描邻接表，用 `next[u]` 记住下次扫描的位置，沿父顶点回溯。`DFSResult` 提供 `order`、`parent`、`component` 和 `component_count`。根和未访问顶点的父顶点为 -1，已访问分支从 0 编号，未访问顶点的分支号为 -1。批量判断两点是否连通时，可先算一次 `dfs(g)`，再比较分支号。

```bash
./run.sh dfs --source 0 < examples/traversal.in                   # 0 4 1 2 3
./run.sh is-connected < examples/traversal.in                    # NO
./run.sh connected --source 0 --target 4 < examples/traversal.in # YES
./run.sh components < examples/traversal.in
```

最后一条命令输出两个分支，孤立点也自成一个分支。`components(g)` 用 `dfs(g)` 的分支号将访问序列分组，返回 `std::vector<std::vector<VertexId>>`，外层按分支号索引。

```text
0 4 1 2 3
5
```

**DFSCV（算法 2.2，推广到非连通图并求割边）**　一次调用返回 `CutResult` 的两个数组。每棵 DFS 树的根有至少两个孩子时才是割点。非根 u 有孩子 v 满足 `low[v] >= dfn[u]` 时，删除 u 会隔开 v 的子树。树边 (u,v) 是割边要求更严格的 `low[v] > dfn[u]`。扫描邻接表时只跳过父边，平行边仍能回到父顶点。例如仅有两条 0 和 1 之间的平行边时，删除任何一条都不会使图断开。

```bash
./run.sh cut-vertices < examples/traversal.in     # 0
./run.sh cut-edges < examples/traversal.in        # 0
printf '2 2\n0 1\n1 0\n' | ./run.sh cut-edges   # 一个空行
```

**BFS（算法 2.3）**　按距离分层入队，首次发现时确定最短距离，以边数计。`BFSResult` 保存访问序列 `order`、可选距离 `distance`、父顶点 `parent` 和父边 `parent_edge`。起点和不可达点没有父顶点及父边，均记为 -1。不可达点的距离和路径均为 `std::nullopt`。有多条最短路时，按加边顺序保留首次到达的那条。已有结果上调用 `path_to(T)` 所需时间和额外空间与路径顶点数成正比，不可达时为 O(1)。

```bash
./run.sh shortest-path --source 4 --target 2 < examples/traversal.in # 4 0 1 2
./run.sh shortest-path --source 0 --target 5 < examples/traversal.in # INF
./run.sh bfs --source 0 < examples/traversal.in
```

最后一条命令的输出见 [traversal_bfs.out](examples/traversal_bfs.out)。

```text
0 0
1 1
2 2
3 1
4 1
5 INF
```

### 3-3 圈和遍历

#### 树、森林和 DFSBpt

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

#### 欧拉迹和欧拉回路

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

[回路用例](examples/circuit.in) 含两条平行边、一个自环和两个孤立点。

```bash
./run.sh hierholzer --circuit < examples/circuit.in
```

一种合法输出如下。验收时应检查相邻顶点、边号覆盖以及是否闭合，允许不同的合法顺序。

```text
1 2 1 1
0 1 2
```

### 3-4 连通度

#### DFSBlk 求块

块是极大的无割点连通子图。一个顶点可以属于多个块，这些共有顶点恰好是原图的割点。每条边恰好属于一个块。割边和它的两个端点构成一个块，每个孤立点也自成一个块。

| 命令 | C++ 接口 | 标准输出 | 最坏时间 | 额外空间（含结果） |
| --- | --- | --- | --- | --- |
| `blocks [--weighted]` | `ps3::dfsblk(g)` | 每块一行，依次为顶点数、顶点编号、边数、原边号 | O(n+m) | O(n+m) |

**输入和返回值**　教材算法 4.1 从非平凡连通简单图出发。库按练习 4.2 处理整个无向图，允许平行边，忽略权值，只读原图。自环若附着在割点上，按极大性它会同时属于多个块，无法保证边集划分。因此本接口拒绝自环和有向图，库抛出 `std::invalid_argument`，命令退出码为 1。零图返回空容器，输出零行。

结果为 `std::vector<ps3::Block>`，每个块的 `vertices` 和 `edges` 保留原编号。按顶点编号升序选根，按加边顺序扫描邻接表，块按回溯出栈的先后输出，孤立点在选为根时输出。块内边按出栈顺序排列，依次读取每条边输入时的两个端点，按首次出现顺序列出顶点。孤立点 u 的一行为 `1 u 0`。

**示例**　[输入](examples/blocks.in)对应教材图 4.2，顶点和边改从 0 编号。以下三个命令依次输出割点、割边和所有块。

```bash
./run.sh cut-vertices < examples/blocks.in   # 1 4
./run.sh cut-edges < examples/blocks.in      # 6 5
./run.sh blocks < examples/blocks.in
```

最后一条命令的[预期输出](examples/blocks.out)如下。前两行是割边 6、5 对应的块。第三行含 4 个顶点 `1 3 0 2` 和 5 条边 `3 2 4 1 0`。最后一行是孤立点 6。

```text
2 4 5 1 6
2 1 4 1 5
4 1 3 0 2 5 3 2 4 1 0
1 6 0
```

**与 DFSCV 的关系**　[DFSCV](src/connectivity/dfscv.cpp) 和 [DFSBlk](src/connectivity/dfsblk.cpp) 都在回溯时更新 `low`。DFSBlk 另用边栈保存尚未分块的边。沿树边向下或沿后向边回到祖先时将边入栈，每条边只入栈一次。从孩子 v 回溯到 u 时，若 `low[v] >= dfn[u]`，v 的子树无法绕开 u 到达 u 的真祖先。此时从栈顶弹到树边 (u,v) 为止，连同这条树边恰好得到一个块。等号也要出块，只有严格大于时这条树边才是割边。

根的每个孩子都满足出块条件。教材伪代码把根的第一个孩子对应的块留到结束时补输出（见第 49–50 页勘误），这里统一在回溯时输出。比如从三角形的任一点出发，根只有一个孩子，仍能输出整个三角形。根至少有两个孩子才是割点。

#### 边连通度与点连通度

[边连通度](src/connectivity/edge_connectivity.cpp)和[点连通度](src/connectivity/vertex_connectivity.cpp)按 CH §4.2、练习 7.18 和 7.20 归约到 [Dinic](#3-10-流网络和最大流)。两个命令均接受无向图，输出一行整数。允许自环、重边和孤立点，忽略权值及自环。非连通图、零图和单顶点图都返回 0。平行边对边连通度分别计数，对点连通度只影响相邻关系。

| 命令 | [C++ 接口](include/ps3/connectivity.h) | 最坏时间上界 | 额外空间 |
| --- | --- | --- | --- |
| `edge-connectivity [--weighted]` | `ps3::edge_connectivity(g)` | O((n+m)²) | O(n+m) |
| `vertex-connectivity [--weighted]` | `ps3::vertex_connectivity(g)` | O(n³(n+m)) | O(n+m) |

- **边连通度**　每条非自环边变成一对反向的单位容量弧，跨割时恰有一条计入割容量。固定源 0，至多枚举 n−1 个汇取最小值，因为任意全局最小割都把 0 和某个汇分开。
- **点连通度**　把 v 拆成入点 v 和出点 v+n，中间连容量 1 的弧。原边变为两个方向的“出点到入点”弧，容量 n。只对不相邻的 s、t 求从 s 的出点到 t 的入点的最大流。删除全部内部点即可分离它们，所以最小割只会切到拆点弧。枚举点对取最小值，所有点对都相邻时返回 n−1。
- **规模**　先用 DFSCV 检查割边或割点，有则对应连通度为 1，否则找到 2 即可停止。每次整数流求解至多增广 F 次，每层次图扫描及每次走路均在 O(n+m) 内。边连通度各次 F 不超过相应汇的度数，总和至多 2m。点连通度至多求解 O(n²) 次，每次 F 小于 n，适合中小规模图。拆点后顶点数和建网后的弧数均须能用 `int` 表示。

[两个三角形共用顶点 0](examples/connectivity.in)，删除 0 就不连通，删除任一条边仍连通。下列命令分别输出 `2` 和 `1`。

```bash
./run.sh edge-connectivity < examples/connectivity.in
./run.sh vertex-connectivity < examples/connectivity.in
```

### 3-5 匹配

四种算法都精确求解**边数最多的匹配**（教材 §5.1.2，练习 5.2–5.4、7.21）。匹配中的边两两没有公共端点。无法直接再加一条边只能说明匹配是极大的，仍可能通过换边增大匹配。

| 命令 | [C++ 接口](include/ps3/matching.h) | 适用图 | 最坏时间 | 额外空间（含结果） |
| --- | --- | --- | --- | --- |
| `hungarian [--weighted]` | `ps3::hungarian(g)` | 二分图 | O(n(n+m)) | O(n) |
| `hopcroft-karp [--weighted]` | `ps3::hopcroft_karp(g)` | 二分图，较大规模优先选用 | O(√n·(n+m)) | O(n) |
| `flow-matching [--weighted]` | `ps3::flow_matching(g)` | 二分图，单位网络 | O(√(n+1)·(n+m+1)) | O(n+m) |
| `blossom [--weighted]` | `ps3::blossom(g)` | 一般图，允许奇圈 | O(n³+nm)，简单图为 O(n³) | O(n) |

**输入**　沿用无向图边表 `n m` 和 m 行 `u v`。加 `--weighted` 时每行写 `u v w`，权值不参与优化。教材默认简单图，库允许平行边、孤立点和多个连通分支。四个算法均只读原图，拒绝有向图和自环。前三个算法复用 3-3 的 `dfsbpt(g)` 自动确定 X、Y，无需另给左右部分的大小。若含奇圈，应使用 `blossom`。违反前提时库抛出 `std::invalid_argument`，命令退出码为 1。

**输出**　第一行是最大匹配数 k，第二行是 k 个原边号，按每条边较小的端点升序排列。同一对端点有平行边时取最先加入的那条。多解时只需检查边号有效、端点互异且边数最优。任何合法输入至少有空匹配，零图和无边图都输出 `0` 和一个空行。

四个函数都返回 `ps3::MatchingResult`，可从 `result.edges` 取原边号，或用 `result.mate[u]` 查询配偶，未饱和时为 `ps3::INVALID_VERTEX`（-1）。`result.size()` 为 k。按 §5.2，完美匹配饱和所有顶点，故 `result.is_perfect()` 检查 `2*k == n` 即可判断原图是否有完美匹配。零图的空匹配是完美匹配。

#### 二分图最大匹配

**增广路**　从未饱和顶点出发，交替走非匹配边和匹配边，到达另一个未饱和顶点。将路上的边与当前匹配 M 作对称差，内部顶点仍各关联一条匹配边，两端新被饱和，匹配数恰好增加 1。由贝尔热定理（定理 5.1），没有 M 增广路时 M 就是最大匹配。

在下面的四顶点图中，先选边 0（0–2）后，顶点 1 和 3 之间没有边。但沿 `1–2–0–3` 增广可换成边 1、2，得到完美匹配。两条命令都输出两行，第一行为 `2`，第二行为 `1 2`。

```bash
printf '4 3\n0 2\n0 3\n1 2\n' | ./run.sh hungarian
printf '4 3\n0 2\n0 3\n1 2\n' | ./run.sh hopcroft-karp
```

两种算法[共用非递归的交错路搜索](src/matching/bipartite.cpp)。走非匹配边时记下前驱，遇到已饱和的顶点时，下一步只能走向它的配偶。找到终点后沿前驱和旧配偶交替回溯，完成增广。

- **匈牙利算法（算法 5.1、5.2）**　从 X 逐个选根做 DFSAP，一次增广一条。教材每次增广后重扫 X，代码按编号依次引入 X 的顶点。加入一个新顶点，最大匹配数至多增加 1。原子图已达到最大，新增的增广路必以这个未饱和的新顶点为端点，所以只需从它搜索一次。
- **霍普克罗夫特-卡普算法（Hopcroft–Karp，算法 5.3–5.5）**　HKInit 将 X 中所有未饱和顶点一起入队。HKBFS 从 X 到 Y 只走非匹配边，反向只走匹配边。按教材第 63 页勘误，层号 d 记录从这些起点出发的最短 M 交错路长度。收齐最浅层的未饱和终点 Y′ 后，HKPaths 从 Y′ 沿层号递减的方向回找，整轮共享访问标记，得到一组极大的、顶点互不相交的最短增广路。各路互不影响，找到一条即可翻转。每轮耗时 O(n+m)，最短增广路长度严格增加，共 O(√n) 轮（定理 5.3、5.4）。

[任务分配用例](examples/matching.in)对应教材图 5.1(b)，顶点和边均改从 0 编号。4 名职员、3 项任务，最多分配 3 项。两条命令的一种合法输出均为第一行 `3`、第二行 `0 3 5`。

```bash
./run.sh hungarian < examples/matching.in
./run.sh hopcroft-karp < examples/matching.in
```

**[最大流求二分图匹配](src/matching/flow_matching.cpp)（练习 7.21）**　按原边号将每条边从 X 定向到 Y，增加源到 X、Y 到汇的弧，容量均为 1。由整数流性质，流量为 1 的原边构成匹配，反之每个匹配也给出等值的流。此网络每个内部点只有一条单位入弧或一条单位出弧。Dinic 每轮找到一组极大的内部点不相交的最短增广路，与 HK 相同，每轮线性、共 O(√(n+1)) 轮。建网后有 n+2 个顶点、m+n 条弧。

```bash
./run.sh flow-matching < examples/matching.in
```

同一任务分配用例的一种输出为第一行 `3`、第二行 `0 3 5`。

#### 一般图最大匹配

**[花算法（Edmonds）](src/matching/blossom.cpp)**　一般图中，同一顶点可能经奇、偶两种长度的交错路到达。若只保留首次访问的奇偶性，就可能漏掉增广路（教材图 5.5）。

1. 先按输入顺序做长度为 1 的增广，得到极大匹配。依次从仍未饱和的顶点出发建交错树，队列里只放能沿偶长交错路到达的顶点。
2. 若一条非匹配边连接树中两个不同的偶点（已收缩的花视作一个点），两条树路的最后一个公共点就是花托，根到花托的公共部分是花梗。把花中各点的 `base` 统一为花托，原来的奇点也可以向外搜索。
3. 收缩时沿花的两侧重写 `parent`，保留原图中的连接。找到另一个未饱和顶点后，沿前驱和原配偶回溯就能展开花并增广，嵌套的花也一样。下一棵树重新初始化收缩状态。

**为什么每个根只需试一次？** 设从根 r 搜索失败时的匹配为 M。之后的增广保留 M 已饱和的全部顶点。若以后能得到同时饱和这些顶点和 r 的匹配 M′，则在 M 与 M′ 的对称差中，从 r 出发的路只能以另一未被 M 饱和的顶点结束。这就是一条当时本应找到的 M 增广路，矛盾。

教材第 67 页给出直接收缩和还原的 O(n²(n+m)) 上界。这里不重建图，每棵树中每个顶点至多入队一次，扫描邻接表共 O(m)。每次收缩耗时 O(n)，收缩后顶点数严格减少，每棵树至多收缩 O(n) 次。至多搜索 n 棵树，得到表中的时间界。

[组队用例](examples/blossom.in)取自教材图 5.2，顶点编号减 1，调整了加边顺序以复现图 5.6 的嵌套花。前 5 条边先配成 5 对。以 0 为根，先将三角形 `2–3–4–2` 收缩到 2，再把包含这朵花的奇圈 `0–1–2–5–6–0` 收缩到 0。展开后沿 `0–1–2–3–4–5–6–7–8–9` 增广，保留 `10–11`，得到 6 对。

```bash
./run.sh blossom < examples/blossom.in
```

一种合法输出如下，边号以示例文件中的顺序为准。

```text
6
5 6 8 10 11 4
```

### 3-6 单源最短路

CH §6.1、TC 第 24 章。给定源点 S，求它到各顶点的最短距离。本节的三条命令都需要 `--source S`，可加 `--weighted` 读取 `u v w`，省略时每条边权为 1。默认无向，按弧方向行走须加 `--directed`。DAG 命令必须显式指定有向图。3-2 的 `bfs`、`shortest-path` 仍只接受无向无权图。

| 命令 | [C++ 接口](include/ps3/shortest_paths.h) | 适用条件 | 最坏时间 | 额外空间（含结果） |
| --- | --- | --- | --- | --- |
| `bellman-ford` | `ps3::bellman_ford(g,S)` | 允许负权，可检测从 S 可达的负圈 | O(n+nm) | O(n) |
| `dag-shortest-paths` | `ps3::dag_shortest_paths(g,S)` | 全图为有向无圈图（DAG），允许负权 | O(n+m) | O(n) |
| `dijkstra` | `ps3::dijkstra(g,S)` | 全图边权非负 | O((n+m) log(n+1)) | O(n) |

**输出和路径**　按编号升序每行输出 `顶点编号 距离`，不可达为 `INF`。DAG 和 Dijkstra 返回 `ps3::ShortestPaths`，Bellman–Ford 返回 `std::optional<ps3::ShortestPaths>`。若存在从 S 可达的负圈，后者返回 `std::nullopt`，命令只输出 `NEGATIVE_CYCLE`，不返回部分距离。其他分支的负圈不影响本次单源查询。

- `result.distance[v]` 为可选的 `Distance`，不可达时为空。`parent[v]`、`parent_edge[v]` 记录前驱和原边号，源点和不可达点均记为 -1。只在距离严格变小时更新，等长最短路任选其一。
- `result.path_to(v)` 用 O(路径顶点数) 时间和空间返回含两端的顶点序列，源点到自身只含源点，不可达返回 `std::nullopt`。源点或目标编号越界抛出 `std::out_of_range`，零图没有合法源点。图类型或边权违反前提抛出 `std::invalid_argument`。
- 3-6 和 3-7 都只读原图，允许平行边、孤立点和自环（DAG 除外）。无向边按两个方向松弛，负权无向边可反复往返使距离无下界，按负圈处理。内部用 GCC 的 128 位整数计算候选距离和重赋权，最终有限距离超出 `long long` 时抛出 `std::overflow_error`，命令退出码为 2。

**松弛顺序**　已知一条从 S 到 u 的路时，尝试用 `d[u] + w(u,v)` 改进 `d[v]`。每个有限估计都对应一条实际走法，因而不会低估最短距离。

- **Bellman–Ford（TC §24.1）** 每轮扫描全部边。第 i 轮结束时，凡有一条最短路至多用 i 条边的顶点，其距离已确定。无可达负圈时至多 n−1 轮即可，第 n 轮仍能改进则有可达负圈。整轮没有改进可提前结束。
- **DAG 最短路（TC §24.2）** 依次取入度为零的点并删除其出弧对入度的贡献。处理 u 时所有前驱都已处理，故只需松弛一次出弧。若处理不足 n 个点，全图有圈，即使圈不可达也报输入错误。
- **Dijkstra（TC §24.3）** 用有序集合维护待定顶点及其距离，改进时替换旧键。每次取距离最小的顶点，非负权保证经其他待定顶点绕行无法再缩短它的距离。

[示例图](examples/shortest_paths.in)中 `0 → 1` 有权 7 和 2 两条弧。取权 2 的弧，再走权 −3 和 0 的弧，得到 `0 → 1 → 2 → 3`，距离为 −1。以下两条命令输出相同。

```bash
./run.sh bellman-ford --source 0 --directed --weighted < examples/shortest_paths.in
./run.sh dag-shortest-paths --source 0 --directed --weighted < examples/shortest_paths.in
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
printf '3 3\n0 2 5\n0 1 2\n1 2 0\n' | ./run.sh dijkstra --source 0 --weighted
```

```text
0 0
1 2
2 2
```

### 3-7 多源最短路

周历中的多源最短路指 TC 第 25 章的**所有顶点对最短路**（APSP）。每一行保留一个源点的结果。两条命令都接受 `[--directed] [--weighted]`，输入沿用 3-6 的边表，无需指定源点。允许负权。

| 命令 | [C++ 接口](include/ps3/shortest_paths.h) | 适用场景 | 最坏时间 | 额外空间（含结果） |
| --- | --- | --- | --- | --- |
| `floyd-warshall` | `ps3::floyd_warshall(g)` | 稠密图 | O(n³+m) | O(n²) |
| `johnson` | `ps3::johnson(g)` | 稀疏图 | O(n(n+m) log(n+1)) | O(n²) |

两者返回 `std::optional<ps3::AllPairsShortestPaths>`。成功时 `AllPairsShortestPaths` 是按源点编号排列的 `std::vector<ShortestPaths>`。用 `rows->at(s).distance[t]` 取距离，`rows->at(s).path_to(t)` 还原路径。命令输出 n 行 n 列的距离矩阵，行是源点，列是终点，均从 0 开始。对角线为 0，不可达为 `INF`，零图返回空矩阵并输出零行。任意分支有负圈时返回 `std::nullopt`，只输出 `NEGATIVE_CYCLE`。

- **Floyd–Warshall（TC §25.2）** 初值取空路和直达边的最小值，保留负自环。按 k 从小到大允许顶点作为中间点。最短路若经过 k，可拆成两段中间点编号都小于 k 的最短路，所以用 `d[i][k] + d[k][j]` 更新 `d[i][j]`，前驱取自后一段。对角线一旦为负就发现负圈。
- **Johnson（TC §25.3）** 把所有顶点的初始距离设为 0，等价于从一个新源点沿零权弧到达全图。用 Bellman–Ford 求势 h。由 `h[v] ≤ h[u] + w(u,v)`，新权 `w′ = w + h[u] − h[v]` 非负。沿路相加时中间点的势相消，相同端点的路径长都改变同一个常数。逐点运行 Dijkstra，再用 `d = d′ − h[s] + h[t]` 还原距离。

```bash
./run.sh floyd-warshall --directed --weighted < examples/shortest_paths.in
./run.sh johnson --directed --weighted < examples/shortest_paths.in
```

两条命令的[预期输出](examples/shortest_paths.out)如下。第 0 行与 3-6 的单源结果一致。

```text
0 2 -1 -1 INF
INF 0 -3 -3 INF
INF INF 0 0 INF
INF INF INF 0 INF
INF INF INF INF 0
```

[另一个用例](examples/directed_weighted.in)中 `0 → 1 → 0` 总权为 −7，顶点 3 孤立。可以对照单源与全图的负圈判定范围。

```bash
./run.sh bellman-ford --directed --weighted --source 3 < examples/directed_weighted.in
./run.sh johnson --directed --weighted < examples/directed_weighted.in  # NEGATIVE_CYCLE
```

第一条命令输出如下。

```text
0 INF
1 INF
2 INF
3 0
```

### 3-8 最小生成树和赋权欧拉图

本节的三个命令都接受无向图。加 `--weighted` 时每条边写 `u v w`，否则边权为 1。允许重边、自环和孤立点，原图保持不变。返回精确最优解，多解任选其一。无解返回 `std::nullopt`，只输出 `NO_SOLUTION`。有向图或不符合要求的边权会触发 `std::invalid_argument`，退出码为 1。权和用 128 位整数累加，最终结果超出 `long long` 时抛出 `std::overflow_error`，退出码为 2。

#### 最小生成树

| 命令 | [C++ 接口](include/ps3/mst.h) | 最坏时间 | 额外空间（含结果） |
| --- | --- | --- | --- |
| `prim [--weighted]` | `ps3::prim(g)` | O((n+m) log(n+1)) | O(n) |
| `kruskal [--weighted]` | `ps3::kruskal(g)` | O(n+m log(m+1)) | O(n+m) |

两者都返回 `std::optional<ps3::MSTResult>`。第一行输出最小权和 `weight`，第二行输出 `edges` 中的 n−1 个原边号。允许负权和零权。自环不能入树，平行边独立比较。非连通图和零图无解，单顶点图输出 `0` 和一个空行。

两种算法每步都选取一条跨越某个割的最轻边，这个割不分开已经选中的任何一棵树。若某棵包含已选边的最小生成树缺少这条边，加上它形成的圈中必有另一条跨割边。换掉后总权不会增加，已选边仍能扩充成最小生成树。

- **[普里姆算法](src/mst/prim.cpp)（CH 算法 6.2）** 从顶点 0 开始扩展一棵树。有序集合中每个候选顶点只保留一项，键为连接它与当前树的最小边权。与 Dijkstra 的区别在于更新时只比较边权，无需累加路径长度。教材分析使用斐波那契堆，表中给出本库 `std::set` 的复杂度。
- **[克鲁斯克尔算法](src/mst/kruskal.cpp)（CH 算法 6.3）** 按权值升序扫描原边号，同权按边号升序。并查集维护当前森林，只有两端分属不同树时才选边并合并。查找时压缩路径，按集合大小合并，选满 n−1 条边即可停止。

[村村通公路用例](examples/mst.in)对应 CH 图 6.4(b)，顶点从 0 编号。最后一个顶点 2 可以通过边 6 或边 7 接入，两条边权值均为 9。

```bash
./run.sh prim --weighted < examples/mst.in
./run.sh kruskal --weighted < examples/mst.in
```

两条命令的一种合法输出如下。验收时应检查所选边连通全部顶点且无圈，权和为 24。

```text
24
0 1 2 6
```

#### 中国邮递员问题

| 命令 | [C++ 接口](include/ps3/traversal.h) | 最坏时间 | 额外空间（含结果） |
| --- | --- | --- | --- |
| `edmonds-johnson [--weighted]` | `ps3::edmonds_johnson(g)` | O(n³+m) | O(n²+m) |

求经过每条边至少一次、最后回到起点的最短闭路线。只接受非负权。CH §6.3 讨论非空连通赋权图。库沿用 3-3 的约定，忽略孤立点，有边的分支超过一个时无解。零图无解，有顶点但没有边时返回代价 0、顶点 0 和空边序列。

返回 `std::optional<ps3::PostmanResult>`。成功时输出三行，依次为最小总权 `cost`、顶点序列 `vertices`、原边号序列 `edges`。首尾顶点相同。每个边号对应相邻两个顶点，允许重复出现，每次都计入权和。检查路线时须按边号区分平行边。

**[埃德蒙兹–约翰逊算法](src/traversal/edmonds_johnson.cpp)（CH 算法 6.4）**　重复一条路径只改变两个端点的度数奇偶性。把一条邮递路线中额外走过的边分解成路径和圈，奇度顶点恰好两两成为路径的端点。去掉圈、将各路径换成最短路都不会增加代价。因此原边权和加上奇度顶点间的最小配对代价就是最优值（CH 定理 6.4）。

1. 取全部 t 个奇度顶点。若 t 为 0，直接求欧拉回路，时间和空间均为 O(n+m)。
2. 复用 3-7 的 Floyd–Warshall，取奇度顶点之间的距离矩阵表示完全赋权图。按原顶点保留前驱边号。此步骤需要 O(n²) 空间和 O(n³+m) 时间，适合能容纳全点对矩阵的中小规模图。
3. 在完全图上求最小权完美匹配。每对沿 `parent_edge` 回溯，将最短路上的边复制到工作图。若选出的路径共享零权边，按经过次数复制，保持各点度数为偶数。
4. 复用 3-3 的 Hierholzer 求欧拉回路，将每条复制边的编号换回原边号。增广图的边数须能用 `int` 表示。

**教材补充**　[带权花算法](src/matching/weighted_blossom.cpp)专用于第 3 步的偶数阶非负权完全图，时间 O(t³)，空间 O(t²)。3-5 的 `blossom` 仍求最大基数匹配。带权版本从空匹配出发，沿松弛量为零的紧边扩展交错森林。同一棵树的两个偶点相遇时缩花，不同树的偶点相遇时增广。搜索停滞时调整对偶变量，使新边变紧或让对偶量降到零的奇花展开。用两倍的对偶量处理半整数，避免浮点比较。配对只在库内部使用，无需单独调用或安装第三方求解器。

[邮递路线用例](examples/postman.in)对应 CH 图 6.2、6.9 和 6.10，顶点编号减 1。原边权和为 34，奇度顶点为 0、4、5、7。配对 (0,5) 和 (4,7)，分别重复路径 `0–1–3–5` 和 `4–7`，额外代价为 4+2。

```bash
./run.sh edmonds-johnson --weighted < examples/postman.in
```

一种合法输出如下，原边号 0、3、6、9 各出现两次。

```text
40
0 1 3 4 0 2 4 6 7 3 5 7 4 7 8 5 3 1 0
0 3 5 2 1 4 8 12 7 6 10 9 9 13 11 6 3 0
```

### 3-9 有向图

本节接口均只读原图，支持自环、重边、孤立点和任意整数权值。使用 `--weighted` 读取三列边表，权值不影响连通性。图方向不符合要求时抛出 `std::invalid_argument`，命令退出码为 1。

| 命令 | [C++ 接口](include/ps3/connectivity.h) | 输入 | 最坏时间 | 额外空间（含结果） |
| --- | --- | --- | --- | --- |
| `strong-orientation [--weighted]` | `ps3::strong_orientation(g)` | 无向图 | O(n+m) | O(n+m) |
| `scc --directed [--weighted]` | `ps3::dfsscc(g)` | 有向图 | O(n+m) | O(n) |
| `is-strongly-connected --directed [--weighted]` | `ps3::is_strongly_connected(g)` | 有向图 | O(n+m) | O(n) |

#### 强连通定向

**[强连通定向](src/connectivity/strong_orientation.cpp)（CH 算法 7.1，练习 7.6、7.7）**　返回 `std::optional<ps3::Graph>`，成功时按原边号输出完整有向图边表，含首行 `n m`。每条边仅确定方向，权值不变。原图不连通或有割边时无解，返回 `std::nullopt` 并输出 `NO_SOLUTION`。约定零图无解，单顶点图可定向。

从 0 做 DFS，树边由父指向子，后向边由后代指向祖先。树边保证根能到达每个点。回溯时若孩子 v 满足 `low[v] > dfn[u]`，则父边是割边，任意定向都只能单向通过。否则 v 的子树可经后向边回到 u 或其祖先，反复向上就能回到根。按边号标记已定向的边，故两条平行边可以定成相反方向，自环保留。两个三角形共用一个点时有割点，但没有割边，仍可以强连通定向。

```bash
./run.sh strong-orientation < examples/orientation.in
./run.sh strong-orientation < examples/orientation.in | ./run.sh is-strongly-connected --directed
printf '3 2\n0 1\n1 2\n' | ./run.sh strong-orientation  # NO_SOLUTION
```

[第一条命令的输入](examples/orientation.in)对应 CH 图 7.4(a)。一种合法输出如下，第二条命令应输出 `YES`。赋权图串联时两端都加 `--weighted`。

```text
4 5
0 1
1 2
3 0
3 1
2 3
```

#### Tarjan 强连通分支

**[Tarjan 与 DFSSCC](src/connectivity/dfsscc.cpp)（CH 算法 7.2、7.3，练习 7.11、7.12）**　`dfsscc` 返回 `ps3::SCCResult`。顶点 u 所在的强连通分支（强连通分量）编号为 `component[u]`，第 i 个分支的顶点列表为 `components[i]`。按顶点编号升序选根，按输入顺序扫描出弧。分支从 0 起按弹出次序编号，命令每个分支输出一行，行内为出栈顺序。恰有一个分支时强连通判定为 `YES`，零图输出零行且判定为 `NO`，孤立点自成分支。

沿树弧回溯时用孩子的 `low` 更新父顶点。遇到已访问的顶点 v 时，只有 v 仍在栈中才用 `dfn[v]` 更新当前点的 `low`。若 `low[u] == dfn[u]`，从栈顶弹到 u 为止恰得一个分支。例如只有弧 `1 → 0` 时，0 在搜索 1 之前已经出栈，此弧不能降低 `low[1]`。实现中用邻接表游标和父顶点代替递归，另用顶点栈保存尚未分组的点。

```bash
./run.sh scc --directed < examples/scc.in
./run.sh is-strongly-connected --directed < examples/scc.in  # NO
```

[强连通分支用例](examples/scc.in)对应 CH 图 7.3(a)，顶点从 0 编号。第一条命令的输出如下。

```text
4
3 1 0
2
```

### 3-10 流网络和最大流

[流网络接口](include/ps3/flow.h)按 CH §7.5 定义流网络。下列命令均须指定 `--directed --weighted`，首行 `n m`，随后 m 行 `u v c`，表示从 u 到 v、容量为 c 的原弧。还须指定 `--source S --sink T`，S、T 是两个不同的合法顶点。

- 容量使用非负整数 `ps3::Capacity`（`long long`）。允许零容量、平行弧、互为反向的原弧、孤立点、进入源和离开汇的弧。自环流量为 0。算法精确求解，不修改原图。
- 最大流命令输出两行，第一行是最大流值 F，第二行按原弧编号从 0 到 m−1 输出 m 个流量。无弧时第二行为空。源汇不可达时 F 为 0，零流也是合法答案。
- 负容量、图类型不符、源汇相同等前提错误抛出 `std::invalid_argument`，越界编号抛出 `std::out_of_range`，CLI 均退出 1。流值超出 `Capacity` 或归约后图的规模超出 `int` 时抛出 `std::overflow_error`，退出 2。

#### 单源单汇

各算法额外空间均为 O(n+m)，含结果。下表给出 m ≥ 1 的最坏时间，m = 0 时为 O(n)。N 表示下文构造的流网络。

| 命令 | 库接口 | 时间 | 选路方式 |
| --- | --- | --- | --- |
| `ford-fulkerson` | `ps3::ford_fulkerson(N)` | O((n+m)(F+1)) | DFS，适合流值较小的整数网络 |
| `edmonds-karp` | `ps3::edmonds_karp(N)` | O(nm²) | BFS，每次增广一条最短路 |
| `dinic` | `ps3::dinic(N)` | O(n²m) | 分层网络和阻塞流，推荐用于归约 |
| `min-cut` | `ps3::dinic(N)` 后用 `ps3::cut_edges(N.graph(), result.source_side)` | O(n²m)，已有结果时提取割只需 O(n+m) | 输出最小源汇割 |

**库用法**　用 `ps3::FlowNetwork N(n, s, t)` 建空网络，逐条调用 `N.add_arc(u, v, c)` 得到原弧号。也可用 `ps3::FlowNetwork N(g, s, t)` 从已有赋权有向图构造。用 `N.graph()`、`N.capacity(id)`、`N.source()`、`N.sink()` 查询结构，`N.set_terminals(s, t)` 可更换端点。每次求解从零流开始，返回 `ps3::MaxFlowResult`，含流值 `value`、逐弧流量 `flow` 和最小割源侧标记 `source_side`。

**[剩余网络](src/flow/residual_network.cpp)**　原弧 i 有两条配对的剩余弧。正向容量为 cᵢ−fᵢ，反向容量为 fᵢ，分别表示还能增加和撤销的流量。搜索只走正剩余容量的弧。按路径最小剩余容量 Δ 增广，经过的弧减 Δ，其配对弧加 Δ，因此各弧满足容量约束，路径内部点的净流量保持为 0。教材按端点合并剩余容量，库按原弧号分开保留，同方向求和与 CH 式 (7.11) 一致。

- **[Ford–Fulkerson](src/flow/ford_fulkerson.cpp)（算法 7.4、练习 7.23）**　迭代 DFS 找到任意增广路。整数容量保证每次至少增加 1，最坏耗时依赖流值。
- **[Edmonds–Karp](src/flow/edmonds_karp.cpp)（补充）**　每次沿弧数最少的增广路推流。源到各点的剩余距离不会缩短，同一剩余弧再次成为瓶颈时，其弧尾距离至少增加 2。
- **[Dinic](src/flow/dinic.cpp)（补充）**　BFS 分层，迭代 DFS 只走通往下一层的弧。同一轮用当前弧游标跳过已耗尽或无法到达汇的分支，直到形成阻塞流。此后若还有增广路，最短长度严格增加。

[输油网络](examples/flow.in)对应 CH 图 7.6(b)，源、汇分别为 0、5。三条命令均得到最大流值 5。

```bash
./run.sh ford-fulkerson --directed --weighted --source 0 --sink 5 < examples/flow.in
./run.sh edmonds-karp --directed --weighted --source 0 --sink 5 < examples/flow.in
./run.sh dinic --directed --weighted --source 0 --sink 5 < examples/flow.in
```

一种合法输出如下。多解时应验证每条弧的流量在 [0,c] 内，中间点流入等于流出，源净流出和汇净流入均等于 F，且 F 等于最小割容量。

```text
5
2 3 0 1 3 0 2 0 3 2
```

#### 最小源汇割

按定理 7.6、7.7，最后一次搜索无法到达汇时，从源可达的顶点形成 S，其余顶点形成 T。从 S 到 T 的弧都满流，反方向的原弧都为零流，所以割容量等于流值。命令按行输出割容量、S 中的顶点、从 S 指向 T 的原弧号（含零容量弧）。两个编号序列均升序，空序列输出空行。

```bash
./run.sh min-cut --directed --weighted --source 0 --sink 5 < examples/flow.in
```

```text
5
0 1 3
4 6
```

#### 最大流的应用

练习 7.18、7.20、7.21 的接口见[边连通度与点连通度](#边连通度与点连通度)和[二分图最大匹配](#二分图最大匹配)。练习 7.22 也可直接用 Dinic 建模。源到部门的容量为可抽调总人数，部门到语言的容量为对应可用人数，语言到汇的容量为需求。若最大流等于总需求，部门到语言的逐弧流量就是调配方案。

### 3-11 独立、覆盖和支配

[公共接口](include/ps3/graph_sets.h)按 CH 第 8 章处理**简单无向图**。输入为 `n m` 和 m 行 `u v`，加 `--weighted` 时改为 `u v w`，忽略权值。允许非连通图和孤立点。有向图、自环和重边均为非法输入，库抛出 `std::invalid_argument`，CLI 退出 1。六个接口都只读 `const ps3::Graph& g`，额外空间均为 O(n)，包含结果。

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
| `vertex-dominate --textbook` | `ps3::vertex_dominate(g, true)` | CH 算法 8.5，保证可行，见下文 | O(n²+m) |

#### 边集算法

- **[边独立](src/graph_sets/edge_independent.cpp)**　要求所选边两两没有公共端点。直接复用 3-5 的 `blossom(g).edges`，沿用匹配的边号顺序。此处限制为简单图，因此花算法的 O(n³+nm) 可写为 O(n³)。
- **[边覆盖](src/graph_sets/edge_cover.cpp)（算法 8.1，练习 8.3）**　要求每个顶点至少关联一条所选边。先取最大匹配 M，再按顶点编号升序给每个未饱和点补上第一条关联边。两个未饱和点若相邻就还能扩大匹配，故补入的边互异。最终共选 n−|M| 条边，按定理 8.2 达到最优。
- **[边支配](src/graph_sets/edge_dominate.cpp)（算法 8.2，练习 8.4）**　按原边号从小到大扫描，遇到两个端点均未饱和的边就选入。所得极大匹配支配所有边，因为每条未选边都和某条已选边有公共端点。最优边支配集中的每条边至多支配两条匹配边，故近似因子为 2。

#### 点集算法

- **[点独立](src/graph_sets/vertex_independent.cpp)（算法 8.3，练习 8.6）**　每轮取剩余图中的最小度点，删除它及其邻点，增量更新度数。后续选点与先前所选点均不相邻。每轮至多删除 Δ+1 个点，得到定理 8.18 的保证。
- **[点覆盖](src/graph_sets/vertex_cover.cpp)（算法 8.4，练习 8.7）**　依次输出 `edge_dominate` 所选边的两个端点，每条边内沿用输入顺序。由极大性可知每条原边都至少有一个端点入选。任意点覆盖至少要从每条匹配边取一个端点，本算法取两个。
- **[点支配](src/graph_sets/vertex_dominate.cpp)（练习 8.8）**　目标是让每个顶点入选或与入选点相邻。默认把每个顶点的闭邻域视为一个集合，每轮在全图中选择能新增支配最多顶点的点。每个点首次被支配时，将它和它的邻点的收益各减 1。把每轮代价 1 均摊给新增支配的点。任意一个最优闭邻域还剩 j 个点未被支配时，贪心至少能新增支配 j 个点，故该闭邻域的总分摊至多为 H₍Δ₊₁₎。

点独立与点支配均按选择顺序返回，同分取编号最小的点。每轮线性扫描选点，至多 n 轮，全部邻接表更新合计 O(n+m)，适合中小规模图。孤立点必定被这两类算法选中。

**对照教材算法 8.5**　加 `--textbook` 后仅从未被支配的点中选择，相当于在剩余图中选最大度点并删除整个闭邻域。这个限制会排除仍能支配其他顶点的候选点。例如两个中心相连且各有 k 个私有叶子（k ≥ 2），选第一个中心后，教材版只能逐个选择另一侧的 k 个叶子，得到 k+1 个点。默认版还能选择第二个中心，只需 2 个点。因此两种策略均得到合法支配集，教材版不承诺对数近似界。

#### 教材示例

[加油站选址图](examples/graph_sets.in)对应 CH 图 8.1(b)，顶点号、边号均减 1。

```bash
./run.sh edge-independent < examples/graph_sets.in
./run.sh edge-cover < examples/graph_sets.in
./run.sh edge-dominate < examples/graph_sets.in
./run.sh vertex-independent < examples/graph_sets.in
./run.sh vertex-cover < examples/graph_sets.in
./run.sh vertex-dominate < examples/graph_sets.in
./run.sh vertex-dominate --textbook < examples/graph_sets.in
```

| 命令 | 第一行 | 第二行 |
| --- | --- | --- |
| `edge-independent` | `5` | `0 3 7 13 14` |
| `edge-cover` | `6` | `0 3 7 13 14 15` |
| `edge-dominate` | `4` | `0 3 7 12` |
| `vertex-independent` | `5` | `8 9 10 0 3` |
| `vertex-cover` | `8` | `0 1 2 3 4 5 6 7` |
| `vertex-dominate` | `3` | `7 2 6` |
| `vertex-dominate --textbook` | `3` | `7 2 8` |

最大匹配与最小边覆盖的第二行各给出一种合法解。验证多解时检查编号、集合性质和目标值，近似算法按上表的保证验收。

### 3-12 染色

三条命令均要求**简单无向图**，可含孤立点和多个连通分支。输入为 `n m` 和 m 行 `u v`，加 `--weighted` 时读取 `u v w` 并忽略权值。自环、重边、有向图或给 DCEC 传入非二分图均属输入错误，退出码为 1。记 Δ 为最大度，零图取 Δ=0。

| 命令 | [库接口](include/ps3/coloring.h) | 保证 | 时间 | 辅助空间 |
| --- | --- | --- | --- | --- |
| `dcec [--weighted]` | `ps3::dcec(g)` | 二分图最优边染色，恰好 Δ 色 | O(n+m√n log(Δ+1)) | O(n+m) |
| `misra-gries [--weighted]` | `ps3::misra_gries(g)` | 一般图边染色，至多比最优解多 1 色 | O(n+nm) | O(n(Δ+1)+m) |
| `vertex-coloring [--weighted]` | `ps3::vertex_coloring(g)` | 贪心点染色，至多 Δ+1 色，不保证最优 | O(n log(n+1)+m) | O(n) |

**输出**　第一行是实际颜色数 k，第二行是取值为 1 到 k 的颜色序列。边染色按输入边号输出 m 项，同一顶点关联的边颜色互异。点染色按顶点编号输出 n 项，每条边的两个端点颜色不同。库返回 `ps3::ColoringResult`，两个字段分别为 `color_count` 和 `color`。无边图的边染色和零图的点染色均输出 `0` 和一个空行。有顶点的无边图点染色只用 1 色。

#### 边染色

[完全二分图 K₃,₃](examples/bipartite_coloring.in) 的每个顶点关联 3 条边，[五边形 C₅](examples/coloring.in) 的奇圈无法用两色交替染边。下面两次调用都用 3 色。

```bash
./run.sh dcec < examples/bipartite_coloring.in
./run.sh misra-gries < examples/coloring.in
```

下表列出一种合法结果。多解时检查颜色数和相邻边的颜色，无需固定颜色排列。

| 命令 | 第一行 | 第二行 |
| --- | --- | --- |
| `dcec` | `3` | `1 2 3 3 1 2 2 3 1` |
| `misra-gries` | `3` | `1 2 1 2 3` |

**[DCEC 分治](src/coloring/dcec.cpp)（算法 9.1–9.3，练习 9.3）**　用 DFSBpt 检查二分性。待处理子图只存原边号，按需给非孤立点临时编号。无边时结束，最大度为 1 时所有边构成一个匹配，共用一种新颜色。

1. 若最大度为奇数且大于 1，MDMatching 在 X、Y 两侧分别只保留该侧最大度点的关联边，各用一次 Hopcroft–Karp。第一个匹配饱和 X 侧全部最大度点。从它漏掉的 Y 侧最大度点出发，沿两个匹配的对称差翻转交替路。原来饱和的 X 点仍被饱和，失去配偶的 Y 点必未被第二个匹配饱和，度小于 Δ。给合并后的匹配单独染一色，余图最大度恰好下降 1。
2. 最大度为偶数时，EulerPartition 优先从奇度点走极长迹，再处理剩余偶闭迹。每条迹交替分边，两个子图的最大度都减半，分别用不同颜色组处理。每层边集互不相交，共 O(log(Δ+1)) 层。最大度点的关联边至少需要 Δ 色，所以结果最优。

**[米什拉-格赖斯算法](src/coloring/misra_gries.cpp)（算法 9.4，练习 9.4）**　按原边号逐条处理，以未染边的一端 u 为扇心。取扇尾缺少的颜色 b，若 u 上有 b 色边，就用该边延长扇。实现遇到共同缺色或重复辐条即可停止扩展。共同缺色时直接旋转扇。遇到重复辐条时，取 u 缺少的颜色 a，翻转从 u 出发的 b、a 双色交替路。若路到达重复辐条的前一个扇点，就旋转全扇，否则只旋转到该扇点。最后用 b 补上空位。每轮多染一条边，保持正常边染色。按顶点和颜色索引的色表支持常数时间找边、取缺色，最大度很大时需留意内存占用。

#### 点染色

**[按度降序贪心](src/coloring/vertex_coloring.cpp)（算法 9.5，练习 9.7）**　同度数按顶点编号升序。用当前顶点编号标记邻点用过的颜色，选最小的未标记正整数。顶点 u 至多试到 d(u)+1，排序后的总工作量为 O(n+m)。Δ+1 是颜色数上界，不能当成固定近似比。

```bash
./run.sh vertex-coloring < examples/coloring.in
```

```text
3
1 2 1 2 3
```

### 3-13 平面

| 命令 | [库接口](include/ps3/planarity.h) | 时间 | 辅助空间 |
| --- | --- | --- | --- |
| `is-planar [--weighted]` | `bool ps3::is_planar(g)` | O(n²+m) | O(n+m) |

**输入输出**　沿用 3-12 的简单无向图边表，权值忽略。可平面输出 `YES`，否则输出 `NO`，均返回 0。零图、无边图和森林都可平面。自环、重边或有向图报输入错误，退出码为 1。接口仅作精确判定，无需提供坐标。

```bash
./run.sh is-planar < examples/planarity.in          # YES
./run.sh is-planar < examples/bipartite_coloring.in # NO
```

[第一个图](examples/planarity.in) 由 K₄ 和三角形共享割点 3 构成，两块都可平面。[第二个图](examples/bipartite_coloring.in) 是 K₃,₃，虽然满足 m ≤ 3n−6，仍不可平面。

**[DMP](src/planarity/dmp.cpp)（算法 10.1，练习 10.5）**

1. n≥3 且 m>3n−6 时直接返回假。其余图用 `dfsblk` 分块，跳过孤立点和桥。各块可沿割点拼接，全图可平面当且仅当每个非平凡块可平面。
2. 每块从任意圈开始，已嵌入子图 H 初始有内外两个面。未嵌入的弦，或 G−V(H) 的连通分支连同它到 H 的边，各形成一个片段。片段与 H 的公共顶点称为固定点。
3. 一个面的边界包含片段的所有固定点时，该面可选。若有片段无面可选，判为不可平面。优先处理只有一个可选面的片段，取一条内部点不在 H 中的固定点间路，将一个可选面分为两个。所有边嵌入后本块通过。
4. 未分裂的片段只需扣除消失的面并计入新面。新片段必接触刚加入的内部点，只可能放进两个新面。用顶点标记更新可选面数量，仅为选中的片段扫描全部面边界找位置。边界总长为 2|E(H)|，通过边数筛查后每轮线性，至多 O(n) 轮。只存边界和计数，无需片段与面的二维表。

## 错误和退出码

标准输出只含结果、帮助或命令列表。构建日志和错误诊断写入标准错误。输入或计算出错时不输出部分解。脚本从自身所在目录构建项目，输入文件路径由调用者所在目录解析。

| 退出码 | 含义 |
| --- | --- |
| `0` | 正常返回，包括判定为 `NO`。构造无解 `NO_SOLUTION`、不可达 `INF` 和检测到负圈 `NEGATIVE_CYCLE` 也属于正常结果 |
| `1` | 未知命令、非法或重复参数、输入格式错误、编号越界、图类型或算法前提不符 |
| `2` | 构建失败、计算溢出或其他执行错误 |

例如以下用例中顶点 2 越界。应看到第 2 行的错误诊断，命令本身没有标准输出，最后打印 `1`。

```bash
printf '2 1\n0 2\n' | ./run.sh degrees || echo "$?"
```

## 构建与测试

在 Ubuntu 终端检查工具链。

```bash
git --version
g++ --version
make --version
ar --version
bash --version
printf '%s\n' '#include <span>' 'static_assert(__cplusplus >= 202002L);' \
  | g++ -std=c++20 -x c++ -fsyntax-only -
```

最后一条命令成功时没有输出。从仓库根目录执行以下命令即可重新构建并测试。

```bash
make clean
make
make test
make debug
```

- `make clean` 仅清理 `build/`。`make` 生成 `build/libps3.a` 和 `build/graph_cli`。两者均支持增量构建，修改头文件会重编译受影响的文件。
- `make test` 自动构建并运行 `build/test_runner` 和 [命令行测试](tests/cli.sh)，任一失败返回非零。测试覆盖图结构、重复调用、整数边界、输入校验、输出和退出码，也会从其他目录调用 `run.sh` 并模拟构建失败。[遍历测试](tests/traversal/)包括十万顶点长链、欧拉迹合法性检查，并穷举了所有五顶点简单图及允许自环、每对端点至多两条边的三顶点图，核对连通分支、割点、割边和二划分。
- [连通性测试](tests/connectivity/)按定义枚举极大的无割点连通导出子图，独立核对全部五顶点简单图和每对端点至多两条边的四顶点无自环图的块顶点集和边集。
- [匹配测试](tests/matching/)枚举所有六顶点简单图和每对端点至多两条边的四顶点无自环图，按定义枚举配对求最优值，核对花算法及适用的三种二分图算法。另检验十万顶点增广路、配偶与边号的一致性、完美匹配和错误输入。命令行测试包含教材的任务分配和嵌套花用例。
- [最短路测试](tests/shortest_paths/)枚举三顶点无自环有向图的 4,096 种情况（每条弧缺失或取权 −1、0、2），用简单路和圈核对距离、负圈判定、路径及原边号。另测无向图、重边、自环、孤立点、十万顶点长链、重赋权和距离溢出。
- [最小生成树测试](tests/mst/)枚举四顶点赋权图的生成树，独立检查 Prim 和 Kruskal。[邮递路线测试](tests/traversal/postman.cpp)直接搜索“当前顶点、已走过的边集”，核对 4,096 种四顶点图上的最优路线，还覆盖 100 个奇度顶点的星图。[带权花算法测试](tests/matching/weighted_blossom.cpp)用小规模状态压缩 DP 验证最小配对代价。
- [有向图测试](tests/connectivity/directed.cpp)在全部 4,096 张四顶点无自环简单有向图上用互相可达关系检查 Tarjan，在全部 1,024 张五顶点简单无向图上枚举定向检查有解性，另测平行边、原权值和十万顶点长链。
- [流网络测试](tests/flow/)枚举 4,096 张四顶点有向图的全部合法源汇割，核对三种最大流算法的流值、逐弧容量、守恒和最小割。另测反向增广、平行弧、容量上限、溢出和十万顶点长链。[边连通度和点连通度测试](tests/connectivity/edge_and_vertex_connectivity.cpp)直接枚举删点集和删边集，覆盖全部五顶点简单图和每对端点至多两条边的四顶点无自环图。
- [独立、覆盖和支配测试](tests/graph_sets/)枚举全部 1,024 张五顶点简单图的点集和边集，独立计算最优值，检查可行性、精确值和近似界。另测零图、孤立点、非法图、重入、最大匹配与极大匹配的差异以及两种点支配策略。
- [染色测试](tests/coloring/)遍历全部 32,768 张六顶点简单图，检查颜色合法性、颜色数上界和二分图边染色的最优性。另测乱序稠密图、奇数最大度和含大量孤立点的星图。
- [平面测试](tests/planarity/)对全部六顶点简单图独立枚举 K₅、细分一条边的 K₅ 和 K₃,₃ 子图，核对 DMP。另测彼得森图、含桥的非连通图、随机三角剖分及添加细分边后的不可平面图。
- `make debug` 在 `build/debug/` 生成带调试信息和标准库断言的静态库、CLI 和测试程序，与默认构建分开。

## 在 C++ 中使用

包含 [ps3/ps3.h](include/ps3/ps3.h) 即可访问公共接口。从根目录运行以下完整示例，预期输出两行。第一行 `4 1` 表示顶点 1 的度和存在重边。第二行 `1 0 3` 分别为到顶点 1 的距离、割边数和欧拉回路边数。

```bash
make
cat > build/example.cpp <<'CPP'
#include <iostream>
#include <ps3/ps3.h>

int main() {
    ps3::Graph g(3);
    g.add_edge(0, 1);
    g.add_edge(1, 0);
    g.add_edge(1, 1);
    std::cout << g.degree(1) << ' ' << ps3::has_parallel_edges(g) << '\n';
    const auto search = ps3::bfs(g, 0);
    const auto cuts = ps3::dfscv(g);
    const auto circuit = ps3::hierholzer(g, true);
    if (!search.distance[1] || !circuit) return 1;
    std::cout << *search.distance[1] << ' ' << cuts.cut_edges.size()
              << ' ' << circuit->edges.size() << '\n';
}
CPP
g++ -std=c++20 -Iinclude build/example.cpp build/libps3.a -o build/example
./build/example
```

### 图对象的约定

[公共类型](include/ps3/types.h)、[Graph 声明](include/ps3/graph.h) 和[性质判定](include/ps3/properties.h) 均在 `ps3` 命名空间中。

| 操作 | 说明 | 时间 |
| --- | --- | --- |
| `Graph(n, direction, mode)` | 建立 n 个顶点、0 条边的图。默认 `Direction::Undirected`、`WeightMode::Unweighted`，可指定 `Direction::Directed`、`WeightMode::Weighted` | O(n) |
| `is_directed()`、`is_weighted()`、`vertex_count()`、`edge_count()` | 查询方向、赋权模式、顶点数、边数 | O(1) |
| `add_vertex()` | 新增孤立点并返回编号 | 均摊 O(1) |
| `add_edge(u,v)`、`add_edge(u,v,w)` | 分别用于无权图和赋权图，返回新边编号。无权边内部权值为 1 | 均摊 O(1) |
| `edge(id)`、`edges()` | 按边号取只读引用或获取按边号排列的只读视图 | O(1) |
| `adj(u)`、`out_adj(u)`、`in_adj(u)` | 获取按加边顺序排列的邻接项视图。`adj` 在有向图中返回出表，后两者仅用于有向图 | O(1) |
| `degree(u)`、`out_degree(u)`、`in_degree(u)` | 查询总度、出度或入度。后两者仅用于有向图 | O(1) |

每条边只存一份，邻接项 `{to,id}` 通过 `edge(id)` 取得权值。无向自环在同一张表中出现两次，边号相同。有向弧 `u → v` 在出表中记录 `v`，在入表中记录 `u`。重边判定按当前顶点标记访问过的邻点，只有同一邻点对应不同边号时才判为重边。无向图忽略端点顺序，有向图区分方向，两者都忽略权值。

新增顶点或边不改变已有编号。图修改后应重新获取引用和 `std::span`。所有查询和判定都只读图，重复调用互不影响。参数或类型错误抛出 `std::invalid_argument`，非法编号抛出 `std::out_of_range`，数量溢出抛出 `std::overflow_error`。

## 接入新算法

1. 在 `include/ps3/` 声明公共接口和结果类型，在 `ps3.h` 中汇总。实现放在 `src/<模块>/`，只通过公共接口访问 `const Graph&`，遍历状态由每次调用独立管理。
2. 在 [cli/commands.h](cli/commands.h) 声明 `Handler`，在 `cli/commands/` 实现，在 [cli/main.cpp](cli/main.cpp) 的 `commands` 表注册命令名、用法、简介和处理函数。列表和帮助会自动更新。可参考[已有命令](cli/commands/graph.cpp)，用 [read_graph](cli/input.h) 读取边表。算法专用参数由对应命令解析。
3. 在 `tests/<模块>/` 增加 `.cpp` 测试文件，参考[图结构测试](tests/core/graph.cpp) 使用 `TEST`、`CHECK` 和 `CHECK_THROWS`。Make 会递归发现源文件，测试用例自动登记。补充 `tests/cli.sh`、`examples/` 及 README 的用例和复杂度说明。
4. 运行 `make test`，再用新输入检查脚本输出和退出码。多解问题应检查解的合法性和目标值。

## 复习索引

按[《2025级第三论域安排》学习周历](http://cslabcms.nju.edu.cn/problem_solving/index.php?title=2025级第三论域安排&oldid=5621)的论题和阅读材料排列。日期取论题所在周，跨周的 OJ 练习按内容归入相应板块。阅读材料和 OT 调研题供复习参考，已交付算法见页首进度表。

| 板块 | 日期 | 论题 | 阅读材料 | CH 章首页（书页 / PDF 页） |
| --- | --- | --- | --- | --- |
| 3-1 | 8.24–8.28 | 图的基本概念 | CH 第 1 章 | 1 / 20 |
| 3-2 | 8.31–9.4 | 连通和遍历 | CH 第 2 章 | 12 / 31 |
| 3-3 | 9.7–9.11 | 圈和遍历 | CH 第 3 章 | 30 / 49 |
| 3-4 | 9.14–9.18 | 连通度 | CH 第 4 章 | 46 / 65 |
| 3-5 | 9.21–9.25 | 匹配 | CH 第 5 章 | 57 / 76 |
| 3-6 | 9.28–10.2 | 单源最短路 | CH §6.1、TC 第 24 章 | 71 / 90 |
| 3-7 | 10.12–10.16 | 多源最短路 | TC 第 25 章 | — |
| 3-8 | 10.19–10.23 | 最小生成树和赋权欧拉图 | CH §6.2、§6.3 | 71 / 90 |
| 3-9 | 10.26–10.30 | 有向图 | CH §7.1–§7.4 | 92 / 111 |
| 3-10 | 11.2–11.6 | 流网络和最大流 | CH §7.5 | 92 / 111 |
| 3-11 | 11.9–11.13 | 独立、覆盖和支配 | CH 第 8 章 | 114 / 133 |
| 3-12 | 11.16–11.20 | 染色 | CH 第 9 章 | 132 / 151 |
| 3-13 | 11.23–11.27 | 平面 | CH 第 10 章 | 150 / 169 |

CH 的 PDF 页码从文件首页计为 1。10.5–10.9 没有新论题。3-7 的 OJ 另列 CH 练习 6.1、6.2，并点名实现 Floyd–Warshall 和 Johnson。
