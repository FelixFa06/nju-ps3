# 连通性

[返回算法索引](../../README.md#算法索引) · [公共接口](../../include/ps3/connectivity.h) · [源码](../../src/connectivity/) · [测试](../../tests/connectivity/) · [课程索引](../course.md)

示例从仓库根目录运行，通用边表和参数见[输入输出](../../README.md#输入输出)。

## 3-2 连通性和割点、割边

输入为无向图，可加 `--weighted`，忽略权值。允许自环、重边和孤立点。顶点 S、T 必须存在。以下用例使用 [traversal.in](../../examples/traversal.in)，其中顶点 5 孤立。查找路径见[遍历](traversal.md)。

本表每项最坏时间为 O(n+m)，额外空间为 O(n)，包含库返回的结果。

| 命令和必需参数 | C++ 接口 | 标准输出 |
| --- | --- | --- |
| `is-connected` | `is_connected(g)` | 全图是否连通，零图为 `NO` |
| `are-connected --source S --target T` | `connected(g,S,T)` | S、T 是否连通，S=T 时为 `YES` |
| `components` | `components(g)` | 每行一个连通分支，按 DFS 访问顺序输出其中的顶点，零图为零行 |
| `cut-vertices` | `dfscv(g).cut_vertices` | 割点编号，升序 |
| `cut-edges` | `dfscv(g).cut_edges` | 割边的原边号，按 DFS 回溯时发现的顺序 |

```bash
./run.sh is-connected < examples/traversal.in                    # NO
./run.sh are-connected -s 0 -t 4 < examples/traversal.in # YES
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

## 3-4 连通度

### DFSBlk 求块

块是极大的无割点连通子图。一个顶点可以属于多个块，这些共有顶点恰好是原图的割点。每条边恰好属于一个块。割边和它的两个端点构成一个块，每个孤立点也自成一个块。

| 命令 | C++ 接口 | 标准输出 | 最坏时间 | 额外空间（含结果） |
| --- | --- | --- | --- | --- |
| `blocks [--weighted]` | `ps3::dfsblk(g)` | 每块一行，依次为顶点数、顶点编号、边数、原边号 | O(n+m) | O(n+m) |

**输入和返回值**　教材算法 4.1 从非平凡连通简单图出发。库按练习 4.2 处理整个无向图，允许平行边，忽略权值，只读原图。自环若附着在割点上，按极大性它会同时属于多个块，无法保证边集划分。因此本接口拒绝自环和有向图，库抛出 `std::invalid_argument`，命令退出码为 1。零图返回空容器，输出零行。

结果为 `std::vector<ps3::Block>`，每个块的 `vertices` 和 `edges` 保留原编号。按顶点编号升序选根，按加边顺序扫描邻接表，块按回溯出栈的先后输出，孤立点在选为根时输出。块内边按出栈顺序排列，依次读取每条边输入时的两个端点，按首次出现顺序列出顶点。孤立点 u 的一行为 `1 u 0`。

**示例**　[输入](../../examples/blocks.in)对应教材图 4.2，顶点和边改从 0 编号。以下三个命令依次输出割点、割边和所有块。

```bash
./run.sh cut-vertices < examples/blocks.in   # 1 4
./run.sh cut-edges < examples/blocks.in      # 6 5
./run.sh blocks < examples/blocks.in
```

最后一条命令的[预期输出](../../examples/blocks.out)如下。前两行是割边 6、5 对应的块。第三行含 4 个顶点 `1 3 0 2` 和 5 条边 `3 2 4 1 0`。最后一行是孤立点 6。

```text
2 4 5 1 6
2 1 4 1 5
4 1 3 0 2 5 3 2 4 1 0
1 6 0
```

**与 DFSCV 的关系**　[DFSCV](../../src/connectivity/dfscv.cpp) 和 [DFSBlk](../../src/connectivity/dfsblk.cpp) 都在回溯时更新 `low`。DFSBlk 另用边栈保存尚未分块的边。沿树边向下或沿后向边回到祖先时将边入栈，每条边只入栈一次。从孩子 v 回溯到 u 时，若 `low[v] >= dfn[u]`，v 的子树无法绕开 u 到达 u 的真祖先。此时从栈顶弹到树边 (u,v) 为止，连同这条树边恰好得到一个块。等号也要出块，只有严格大于时这条树边才是割边。

根的每个孩子都满足出块条件。教材伪代码把根的第一个孩子对应的块留到结束时补输出（见第 49–50 页勘误），这里统一在回溯时输出。比如从三角形的任一点出发，根只有一个孩子，仍能输出整个三角形。根至少有两个孩子才是割点。

### 边连通度与点连通度

[边连通度](../../src/connectivity/edge_connectivity.cpp)和[点连通度](../../src/connectivity/vertex_connectivity.cpp)按 CH §4.2、练习 7.18 和 7.20 归约到 [Dinic](flow.md)。两个命令均接受无向图，输出一行整数。允许自环、重边和孤立点，忽略权值及自环。非连通图、零图和单顶点图都返回 0。平行边对边连通度分别计数，对点连通度只影响相邻关系。

| 命令 | [C++ 接口](../../include/ps3/connectivity.h) | 最坏时间上界 | 额外空间 |
| --- | --- | --- | --- |
| `edge-connectivity [--weighted]` | `ps3::edge_connectivity(g)` | O((n+m)²) | O(n+m) |
| `vertex-connectivity [--weighted]` | `ps3::vertex_connectivity(g)` | O(n³(n+m)) | O(n+m) |

- **边连通度**　每条非自环边变成一对反向的单位容量弧，跨割时恰有一条计入割容量。固定源 0，至多枚举 n−1 个汇取最小值，因为任意全局最小割都把 0 和某个汇分开。
- **点连通度**　把 v 拆成入点 v 和出点 v+n，中间连容量 1 的弧。原边变为两个方向的“出点到入点”弧，容量 n。只对不相邻的 s、t 求从 s 的出点到 t 的入点的最大流。删除全部内部点即可分离它们，所以最小割只会切到拆点弧。枚举点对取最小值，所有点对都相邻时返回 n−1。
- **规模**　先用 DFSCV 检查割边或割点，有则对应连通度为 1，否则找到 2 即可停止。每次整数流求解至多增广 F 次，每层次图扫描及每次走路均在 O(n+m) 内。边连通度各次 F 不超过相应汇的度数，总和至多 2m。点连通度至多求解 O(n²) 次，每次 F 小于 n，适合中小规模图。拆点后顶点数和建网后的弧数均须能用 `int` 表示。

[两个三角形共用顶点 0](../../examples/connectivity.in)，删除 0 就不连通，删除任一条边仍连通。下列命令分别输出 `2` 和 `1`。

```bash
./run.sh edge-connectivity < examples/connectivity.in
./run.sh vertex-connectivity < examples/connectivity.in
```

## 3-9 有向图

本节接口均只读原图，支持自环、重边、孤立点和任意整数权值。使用 `--weighted` 读取三列边表，权值不影响连通性。图方向不符合要求时抛出 `std::invalid_argument`，命令退出码为 1。

| 命令 | [C++ 接口](../../include/ps3/connectivity.h) | 输入 | 最坏时间 | 额外空间（含结果） |
| --- | --- | --- | --- | --- |
| `strong-orientation [--weighted]` | `ps3::strong_orientation(g)` | 无向图 | O(n+m) | O(n+m) |
| `scc --directed [--weighted]` | `ps3::dfsscc(g)` | 有向图 | O(n+m) | O(n) |
| `is-strongly-connected --directed [--weighted]` | `ps3::is_strongly_connected(g)` | 有向图 | O(n+m) | O(n) |

### 强连通定向

**[强连通定向](../../src/connectivity/strong_orientation.cpp)（CH 算法 7.1，练习 7.6、7.7）**　返回 `std::optional<ps3::Graph>`，成功时按原边号输出完整有向图边表，含首行 `n m`。每条边仅确定方向，权值不变。原图不连通或有割边时无解，返回 `std::nullopt` 并输出 `NO_SOLUTION`。约定零图无解，单顶点图可定向。

从 0 做 DFS，树边由父指向子，后向边由后代指向祖先。树边保证根能到达每个点。回溯时若孩子 v 满足 `low[v] > dfn[u]`，则父边是割边，任意定向都只能单向通过。否则 v 的子树可经后向边回到 u 或其祖先，反复向上就能回到根。按边号标记已定向的边，故两条平行边可以定成相反方向，自环保留。两个三角形共用一个点时有割点，但没有割边，仍可以强连通定向。

```bash
./run.sh strong-orientation < examples/orientation.in
./run.sh strong-orientation < examples/orientation.in | ./run.sh is-strongly-connected -d
printf '3 2\n0 1\n1 2\n' | ./run.sh strong-orientation  # NO_SOLUTION
```

[第一条命令的输入](../../examples/orientation.in)对应 CH 图 7.4(a)。一种合法输出如下，第二条命令应输出 `YES`。赋权图串联时两端都加 `--weighted`。

```text
4 5
0 1
1 2
3 0
3 1
2 3
```

### Tarjan 强连通分支

**[Tarjan 与 DFSSCC](../../src/connectivity/dfsscc.cpp)（CH 算法 7.2、7.3，练习 7.11、7.12）**　`dfsscc` 返回 `ps3::SCCResult`。顶点 u 所在的强连通分支（强连通分量）编号为 `component[u]`，第 i 个分支的顶点列表为 `components[i]`。按顶点编号升序选根，按输入顺序扫描出弧。分支从 0 起按弹出次序编号，命令每个分支输出一行，行内为出栈顺序。恰有一个分支时强连通判定为 `YES`，零图输出零行且判定为 `NO`，孤立点自成分支。

沿树弧回溯时用孩子的 `low` 更新父顶点。遇到已访问的顶点 v 时，只有 v 仍在栈中才用 `dfn[v]` 更新当前点的 `low`。若 `low[u] == dfn[u]`，从栈顶弹到 u 为止恰得一个分支。例如只有弧 `1 → 0` 时，0 在搜索 1 之前已经出栈，此弧不能降低 `low[1]`。实现中用邻接表游标和父顶点代替递归，另用顶点栈保存尚未分组的点。

```bash
./run.sh scc -d < examples/scc.in
./run.sh is-strongly-connected -d < examples/scc.in  # NO
```

[强连通分支用例](../../examples/scc.in)对应 CH 图 7.3(a)，顶点从 0 编号。第一条命令的输出如下。

```text
4
3 1 0
2
```
