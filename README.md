# 问题求解（三）- 图算法库

C++20 静态库和命令行工具，覆盖课程 3-1 至 3-13 的 10 个功能模块、52 条命令。可从标准输入运行单个用例，也可以在 C++ 中复用图对象和算法结果。

[快速开始](#快速开始) · [输入输出](#输入输出) · [算法索引](#算法索引) · [C++ 接口](docs/api.md) · [课程索引](docs/course.md) · [测试说明](docs/testing.md)

## 快速开始

### 1. 环境与构建

项目使用 C++20，目标环境为 WSL Ubuntu 26.04，依赖 GCC、GNU Make、GNU Binutils 和 Bash，测试还用到 awk 和 diff。核心库无第三方库依赖，部分算法使用 GCC 的 128 位整数扩展。

在 Ubuntu 环境下安装依赖

```bash
sudo apt update
sudo apt install build-essential git mawk diffutils
```

从仓库根目录执行

```bash
make -j4       # 并行构建静态库和命令行工具
make test      # 运行全部自动化测试
```

### 2. 查看可用算法

```bash
./run.sh --list          # 列出全部算法命令
./run.sh --help          # 查看分组帮助
./run.sh dinic --help    # 查看指定算法的参数、约束和示例
```

### 3. 运行测试用例

统一调用格式

```text
./run.sh <算法命令> [选项] < 输入文件
```

使用仓库自带的测试用例，输出第一行应为最大流值 `5`。

```bash
./run.sh dinic -dw -s 0 -t 5 < examples/flow.in
```

使用自定义测试用例，计算从顶点 0 到各顶点的最短距离。

```bash
printf '4 4\n0 1 2\n0 2 8\n1 3 3\n2 3 1\n' | ./run.sh dijkstra -dw -s 0
```

预期输出

```text
0 0
1 2
2 8
3 5
```

> **运行说明**
>
> - 建议批量测试前执行一次 `make -j4`，避免首次调用时产生编译开销。
> - `run.sh` 支持自动增量构建，源码未变时会复用已有构建产物。
> - 所有算法均支持非交互式调用，每次调用处理一个测试用例。
> - 运行算法时，标准输出仅包含计算结果，错误信息写入标准错误。

## 输入输出

`./run.sh <命令> [选项] < 输入文件` 每次读取一个用例。首行 `n m` 为顶点数和边数，随后恰好 m 行。顶点编号为 0 至 n−1，边按输入顺序从 0 编号。n、m 须为非负 `int`，零图没有合法的起点。默认无向、无权，每行 `u v`。

| 选项 | 含义 |
| --- | --- |
| `-d` / `--directed` | 有向图，每行从 u 指向 v |
| `-w` / `--weighted` | 每行 `u v w`，w 为有符号 `long long` 整数。未赋权时边权为 1 |
| `-s S` / `--source S` | 源点 |
| `-t T` / `--target T` | 目标点，流网络中表示汇点 |
| `--circuit` | Fleury、Hierholzer 只接受闭合的欧拉迹 |
| `-h` / `--help` | 单独使用或紧跟命令名查看帮助 |
| `--list` | 单独使用，输出纯文本命令列表 |

可换序、混用长短选项，支持 `-dw`、`-wd`、`-s0`、`-t5`。仅 d 和 w 能组合，不能重复指定同一选项。表中方括号表示可选，实际调用时去掉括号。

- 标准输出只含结果，行内以单个空格分隔，空序列占一个空行。判定为 `YES` 或 `NO`。无解为 `NO_SOLUTION`，不可达为 `INF`，检测到负圈为 `NEGATIVE_CYCLE`。这些均返回 **0**。
- 输入错误、图类型不符、参数非法或顶点越界返回 **1**。构建失败、计算溢出或其他执行错误返回 **2**。错误诊断和构建日志写入标准错误，失败时不输出部分解。
- 除明确限制外，允许自环、重边、孤立点和非连通图。简单图禁止自环和重边。存在多解时按合法性和目标值验收，近似算法按保证验收。

## 算法索引

每个模块的标题链接到详细说明、完整用例和空间复杂度。表内给出建图后的最坏时间，读取边表另需 O(n+m)。C++ 接口位于 `ps3` 命名空间，g 为图，Δ 为最大度。

### [图的基本操作](docs/algorithms/core.md)

四条命令均可加 `-d` 和 `-w`。无向自环对度数贡献 2，有向图按方向区分重边。

| 命令 | C++ 接口 | 输出 | 时间 |
| --- | --- | --- | --- |
| `degrees` | `g.degree(u)` 等 | 按顶点逐行输出 `u 总度`，有向图再追加出度、入度 | O(n) |
| `has-self-loop` | `has_self_loop(g)` | 是否有自环 | O(m) |
| `has-parallel-edges` | `has_parallel_edges(g)` | 是否有重边 | O(n+m) |
| `is-simple` | `is_simple(g)` | 是否为简单图 | O(n+m) |

### [遍历、欧拉迹与邮递路线](docs/algorithms/traversal.md)

只接受无向图。`bfs` 和 `bfs-path` 只接受无权图，其余可加 `-w`，仅邮递路线使用权值。

| 命令 | C++ 接口 | 输出或约束 | 时间 |
| --- | --- | --- | --- |
| `dfs -s S` | `dfs(g,S).order` | 从 S 可达的顶点访问序列 | O(n+m) |
| `bfs -s S` | `bfs(g,S).distance` | 按编号逐行输出 `顶点 距离` | O(n+m) |
| `bfs-path -s S -t T` | `bfs(g,S).path_to(T)` | 一条最短路的顶点序列，含两端 | O(n+m) |
| `is-tree` | `is_tree(g)` | 是否为树 | O(n+m) |
| `is-forest` | `is_forest(g)` | 是否为森林 | O(n+m) |
| `is-bipartite` | `is_bipartite(g)` | 是否为二分图 | O(n+m) |
| `bipartition` | `dfsbpt(g)` | 分两行输出 X、Y 的顶点，或无解 | O(n+m) |
| `has-euler-trail` | `has_euler_trail(g)` | 是否有欧拉迹，含回路 | O(n+m) |
| `has-euler-circuit` | `has_euler_circuit(g)` | 是否有欧拉回路 | O(n+m) |
| `fleury [--circuit]` | `fleury(g)` | 顶点、原边号各一行，或无解 | O(n+m(n+m)) |
| `hierholzer [--circuit]` | `hierholzer(g)` | 同上 | O(n+m) |
| `edmonds-johnson` | `edmonds_johnson(g)` | 非负权。输出最小总权、顶点、原边号三行，或无解 | O(n³+m) |

### [连通性](docs/algorithms/connectivity.md)

均可加 `-w`。最后两条要求有向图，其余要求无向图。判定全图连通或强连通时，零图返回 `NO`。

| 命令 | C++ 接口 | 输出或约束 | 时间 |
| --- | --- | --- | --- |
| `is-connected` | `is_connected(g)` | 全图是否连通 | O(n+m) |
| `are-connected -s S -t T` | `connected(g,S,T)` | 两点是否连通 | O(n+m) |
| `components` | `components(g)` | 每行一个连通分支的顶点 | O(n+m) |
| `cut-vertices` | `dfscv(g).cut_vertices` | 割点编号，升序 | O(n+m) |
| `cut-edges` | `dfscv(g).cut_edges` | 割边的原边号 | O(n+m) |
| `blocks` | `dfsblk(g)` | 禁止自环。每块一行，依次为点数、顶点、边数、边号 | O(n+m) |
| `edge-connectivity` | `edge_connectivity(g)` | 全图边连通度 | O((n+m)²) |
| `vertex-connectivity` | `vertex_connectivity(g)` | 全图点连通度 | O(n³(n+m)) |
| `strong-orientation` | `strong_orientation(g)` | 按原边号输出完整有向边表，含首行，或无解 | O(n+m) |
| `scc -d` | `dfsscc(g)` | 每行一个强连通分支的顶点 | O(n+m) |
| `is-strongly-connected -d` | `is_strongly_connected(g)` | 全图是否强连通 | O(n+m) |

### [匹配](docs/algorithms/matching.md)

无自环无向图，允许平行边。可加 `-w`，忽略权值。第一行是最大匹配数，第二行是对应的原边号。

| 命令 | C++ 接口 | 适用图 | 时间 |
| --- | --- | --- | --- |
| `hungarian` | `hungarian(g)` | 二分图 | O(n(n+m)) |
| `hopcroft-karp` | `hopcroft_karp(g)` | 二分图 | O(√n·(n+m)) |
| `flow-matching` | `flow_matching(g)` | 二分图，归约到最大流 | O(√(n+1)·(n+m+1)) |
| `blossom` | `blossom(g)` | 一般图 | O(n³+nm) |

### [最短路](docs/algorithms/shortest_paths.md)

均支持 `-d`、`-w`，DAG 必须加 `-d`。前三条按顶点编号逐行输出 `顶点 距离`，后两条按源点输出 n×n 距离矩阵。Bellman–Ford 只检查源点可达的负圈，多源算法检查全图。

| 命令 | C++ 接口 | 适用条件 | 时间 |
| --- | --- | --- | --- |
| `bellman-ford -s S` | `bellman_ford(g,S)` | 允许负权 | O(n+nm) |
| `dag-sssp -d -s S` | `dag_sssp(g,S)` | 有向无圈图，允许负权 | O(n+m) |
| `dijkstra -s S` | `dijkstra(g,S)` | 全图边权非负 | O((n+m) log(n+1)) |
| `floyd-warshall` | `floyd_warshall(g)` | 适合稠密图 | O(n³+m) |
| `johnson` | `johnson(g)` | 适合稀疏图 | O(n(n+m) log(n+1)) |

### [最小生成树](docs/algorithms/mst.md)

无向图，可加 `-w`，允许负权。第一行是最小总权，第二行是 n−1 个原边号。零图和非连通图无解。

| 命令 | C++ 接口 | 时间 |
| --- | --- | --- |
| `prim` | `prim(g)` | O((n+m) log(n+1)) |
| `kruskal` | `kruskal(g)` | O(n+m log(m+1)) |

### [流网络与最大流](docs/algorithms/flow.md)

四条命令均须加 **`-dw -s S -t T`**。每行 `u v c` 表示容量为非负整数 c 的有向弧，源汇必须不同。N 为 `FlowNetwork`，F 为最大流值。下表按 m≥1 计，无弧时均为 O(n)。

| 命令 | C++ 接口 | 输出，按行排列 | 时间 |
| --- | --- | --- | --- |
| `ford-fulkerson` | `ford_fulkerson(N)` | 最大流值、按原弧号排列的流量 | O((n+m)(F+1)) |
| `edmonds-karp` | `edmonds_karp(N)` | 同上 | O(nm²) |
| `dinic` | `dinic(N)` | 同上 | O(n²m) |
| `min-cut` | `dinic(N)` 和 `cut_edges` | 割容量、源侧顶点、割中原弧号 | O(n²m) |

### [独立、覆盖和支配](docs/algorithms/graph_sets.md)

简单无向图，可加 `-w`，忽略权值。第一行是集合大小，第二行是原边号或顶点编号。后四条给出近似解，Hₖ 为第 k 个调和数。

| 命令 | C++ 接口 | 目标与保证 | 时间 |
| --- | --- | --- | --- |
| `edge-independent` | `edge_independent(g)` | 最大边独立集，精确 | O(n³) |
| `edge-cover` | `edge_cover(g)` | 最小边覆盖集，精确，有孤立点时无解 | O(n³) |
| `edge-dominate` | `edge_dominate(g)` | 最小边支配集，2 近似 | O(n+m) |
| `vertex-independent` | `vertex_independent(g)` | 最大点独立集，Δ+1 近似 | O(n²+m) |
| `vertex-cover` | `vertex_cover(g)` | 最小点覆盖集，2 近似 | O(n+m) |
| `vertex-dominate` | `vertex_dominate(g)` | 最小点支配集，H₍Δ₊₁₎ 近似 | O(n²+m) |

### [染色](docs/algorithms/coloring.md)

简单无向图，可加 `-w`，忽略权值。第一行是实际颜色数 k，第二行按边号或顶点编号输出 1 至 k 的颜色。相邻的边或相邻的点颜色必须不同。

| 命令 | C++ 接口 | 目标与保证 | 时间 |
| --- | --- | --- | --- |
| `dcec` | `dcec(g)` | 二分图最优边染色，恰好 Δ 色 | O(n+m√n log(Δ+1)) |
| `misra-gries` | `misra_gries(g)` | 一般图边染色，至多 Δ+1 色 | O(n+nm) |
| `vertex-coloring` | `vertex_coloring(g)` | 贪心点染色，至多 Δ+1 色 | O(n log(n+1)+m) |

### [可平面性](docs/algorithms/planarity.md)

| 命令 | C++ 接口 | 输入与输出 | 时间 |
| --- | --- | --- | --- |
| `is-planar` | `is_planar(g)` | 简单无向图，可加 `-w`。可平面输出 `YES`，否则 `NO` | O(n²+m) |

## 在 C++ 中使用

运行 `make` 生成 `build/libps3.a` 和 `build/graph_cli`。在源文件 `main.cpp` 中包含 `<ps3/ps3.h>`，以 `g++ -std=c++20 -Iinclude main.cpp build/libps3.a -o main` 链接。

```cpp
#include <ps3/ps3.h>

int main() {
    ps3::Graph g(3);
    g.add_edge(0, 1);
    g.add_edge(1, 2);
    return ps3::bfs(g, 0).distance[2] == 2 ? 0 : 1;
}
```

## 项目结构与文档

| 路径 | 内容 |
| --- | --- |
| [include/ps3/](include/ps3/) · [src/](src/) | 公共头文件、算法实现和 [C++ API 手册](docs/api.md) |
| [cli/](cli/) · [run.sh](run.sh) | 命令注册、输入输出与构建入口，见[设计与开发指南](docs/design.md) |
| [examples/](examples/) · [tests/](tests/) | 示例输入、库测试与命令行验收，见[测试说明](docs/testing.md) |
| [docs/algorithms/](docs/algorithms/) | 10 个模块的算法详解，按课程查阅请看[课程索引](docs/course.md) |
