# 图算法库设计决议

本文记录后续实现应遵守的约定。文中的 C++ 声明和命令用于说明接口设计。已交付的算法和实际可运行的命令以 [README](../README.md) 为准。

复习和交付按[课程周历的图论板块](../README.md#复习索引)（3-1 至 3-13）推进。程龚《图论与算法》（CH）和《算法导论》第 3 版（TC）的章节用于定位阅读材料。代码继续按功能组织，同一模块可供多个板块复用。例如 3-6 单源最短路（CH §6.1、TC 第 24 章）和 3-7 多源最短路（TC 第 25 章）共用最短路模块，CH §6.2、§6.3 归入 3-8。

## 1. 构建与目录

目标环境为 WSL Ubuntu 26.04，采用 C++20、GCC、GNU Make、Bash 和自建测试程序。库只依赖 C++ 标准库，头文件统一使用 `.h` 后缀，公共符号置于 `ps3` 命名空间。类和结构体使用大驼峰命名，函数、变量和文件名使用小写下划线，CLI 子命令使用小写连字符。

| 路径 | 约定 |
| --- | --- |
| `include/ps3/` | `types.h` 定义公共类型，`graph.h` 声明图类，`ps3.h` 汇总公共接口。每个功能模块提供一个公共头文件 |
| `src/` | `core/` 实现图结构，其余按功能划分。每个主要算法一个实现文件，共享核心计算的算法可以合并 |
| `cli/` | 统一入口、命令注册、参数解析、输入校验及输出。具体命令放在 `commands/` |
| `tests/` | 测试入口及按功能划分的库测试、命令行测试 |
| `examples/` | 可重用的输入文件和预期结果 |
| `docs/` | 设计决议、必要的推导和补充说明 |
| `build/` | 生成文件，不纳入版本控制 |

根目录的 `Makefile` 负责构建。默认 `make` 生成 `build/libps3.a` 和 `build/graph_cli`。测试程序 `build/test_runner` 与 CLI 链接同一份静态库。`make test` 构建所需目标并运行全部测试，任意失败应返回非零退出码。`make debug` 使用独立的调试构建目录，`make clean` 仅清理构建产物。用编译器生成的依赖文件跟踪头文件修改，保证增量构建正确。

### 外部接口规范，内部算法轻量

公共接口明确图类型、参数、结果和错误处理。命令行层负责输入输出。算法尽量按教材的步骤组织，用局部变量和简单循环直接表达关键判据。允许少量重复，尤其是拆开后能独立读懂每个算法时。仅在能简化调用和阅读时提取公共逻辑。

### 遍历和连通性

`traversal.h` 统一声明 DFS、BFS、树与森林判定、二划分、欧拉迹和最优邮递路线接口。欧拉迹算法的实现放在 `src/traversal/euler.cpp`。二划分和欧拉迹判定都复用 DFS。`connectivity.h` 声明连通性查询、割点、割边、块、强连通分支和强连通定向的接口。`is_connected`、`connected` 和 `components` 直接复用普通 DFS。

DFS、DFSCV 和 DFSBlk 都用 `next[u]` 记录下一条待扫描的邻接项，沿 `parent[u]` 回溯，避免长链递归过深。DFSCV 和 DFSBlk 各自维护 `dfn`、`low` 和父边，便于对照教材阅读。

- [DFSCV](../src/connectivity/dfscv.cpp) 回溯时判割点和割边。弗勒里算法可传入已走过的边，查询剩余图的割边。
- [DFSBlk](../src/connectivity/dfsblk.cpp) 回溯时从边栈弹出一个块。只收集各块的顶点和边。
- [DFSSCC](../src/connectivity/dfsscc.cpp) 根据分支编号判断已访问点是否仍在栈中。[强连通定向](../src/connectivity/strong_orientation.cpp) 在同一次 DFS 中定向和检查割边，按原边号重建有向图。

原有调用名保持不变，`traversal.h` 包含 `connectivity.h` 以兼容已有代码。

### 最短路

[最短路接口](../include/ps3/shortest_paths.h)按源点组织结果。3-6 返回一行 `ShortestPaths`，3-7 按源点编号收集各行。每行用可选距离区分不可达和合法权值，另存前驱顶点和原边号。Bellman–Ford、Floyd–Warshall 和 Johnson 在结果外层用 `std::optional` 表示检测到负圈时无法给出完整结果。前者只看源点可达部分，后两者检查全图。

Johnson 复用 Bellman–Ford 的松弛过程和 Dijkstra 的有序集合，按需计算重赋权，不改写原图。内部用 GCC 的 128 位整数保存中间值，返回前检查最终有限距离能否存入 `Distance`。拓扑排序目前仅供 DAG 最短路内部使用。

### 最小生成树和赋权欧拉图

[最小生成树模块](../src/mst/)内的 Prim、Kruskal 共用结果和权和检查。并查集只在 Kruskal 内维护。两种方法都返回原边号。

[Edmonds–Johnson](../src/traversal/edmonds_johnson.cpp) 在工作副本上复制最短路，再调用 Hierholzer。将增广图的欧拉迹映射回原图后，原边号可以重复，因此单独使用 `PostmanResult`。[带权花算法](../src/matching/weighted_blossom.cpp)仅在内部处理奇度顶点的完全图距离矩阵，3-5 的最大基数匹配接口保持原状。

### 流网络与归约

[FlowNetwork](../include/ps3/flow.h) 组合赋权有向图和一对源汇。原弧权值作为非负容量，图结构通过只读接口访问。可以更换源汇，求解结果只描述求解当时的网络。FF、EK 和 Dinic 分别实现搜索过程，共用[剩余网络](../src/flow/residual_network.h)和 `MaxFlowResult`。每次调用从零流开始，原图不存流量。

剩余弧编号用 `std::size_t`。原弧 i 对应 2i 和 2i+1，异或 1 可定位配对弧，平行弧和反向原弧均独立维护。每对容量和保持不变，只需在流值累加前检查溢出。最后一次搜索的可达标记给出最小割源侧。

[边连通度](../src/connectivity/edge_connectivity.cpp)、[点连通度](../src/connectivity/vertex_connectivity.cpp)和[二分图匹配](../src/matching/flow_matching.cpp)各自在原模块完成建网、调用 Dinic 和结果还原，流模块无需依赖这些应用。

### 独立、覆盖和支配

[graph_sets](../include/ps3/graph_sets.h) 只处理简单无向图。六个问题各有一个[实现文件](../src/graph_sets/)，返回原始编号序列，集合大小由 `size()` 取得。边独立、边覆盖用花算法求最大匹配。边支配和点覆盖共用按原边号贪心选出的极大匹配，避免混淆两种匹配的计算代价和最优性。

点独立和点支配仅更新局部数组，保留原图及编号。点支配默认允许已被支配的顶点继续作为候选，`--textbook` 复现 CH 算法 8.5 删除闭邻域的规则。两种模式的收益更新相同，候选范围和近似保证不同。

### 染色和可平面性

[染色模块](../include/ps3/coloring.h)共用 `ColoringResult`，按原边号或顶点编号返回从 1 开始的颜色。DCEC 复用 DFSBpt 和 Hopcroft–Karp，最大度匹配、欧拉划分仅供分治使用。Misra–Gries 的色表和扇只在一次调用内有效。

[可平面性判定](../src/planarity/dmp.cpp)先用 DFSBlk 分块，再在每个非平凡块内维护面边界和片段的可选面数量。只公开 `is_planar`，图对象无需保存嵌入或坐标。染色、可平面性与集合算法共用简单无向图检查。

## 2. 图对象和编号

统一使用 `Graph`，在构造时选择方向和赋权模式，建图后这两个属性保持不变。树、二分图、简单图等通过性质判定或构造结果表达。流网络等需要额外数据的结构按需组合图对象。

```cpp
using VertexId = int;
using EdgeId = int;
inline constexpr VertexId INVALID_VERTEX = -1;
inline constexpr EdgeId INVALID_EDGE = -1;

using Weight = long long;
using Distance = long long;
using Capacity = long long;
using Cost = long long;

enum class Direction { Undirected, Directed };
enum class WeightMode { Unweighted, Weighted };

struct Edge {
    VertexId u, v;
    Weight weight;
};

struct AdjEntry {
    VertexId to;
    EdgeId id;
};
```

核心接口草案如下，省略私有成员和矩阵转换接口。

```cpp
class Graph {
public:
    explicit Graph(int n,
                   Direction direction = Direction::Undirected,
                   WeightMode mode = WeightMode::Unweighted);
    bool is_directed() const;
    bool is_weighted() const;
    int vertex_count() const;
    int edge_count() const;
    VertexId add_vertex();
    EdgeId add_edge(VertexId u, VertexId v);
    EdgeId add_edge(VertexId u, VertexId v, Weight w);
    const Edge& edge(EdgeId id) const;
    std::span<const Edge> edges() const;
    std::span<const AdjEntry> adj(VertexId u) const;
    std::span<const AdjEntry> out_adj(VertexId u) const;
    std::span<const AdjEntry> in_adj(VertexId u) const;
    std::size_t degree(VertexId u) const;
    std::size_t out_degree(VertexId u) const;
    std::size_t in_degree(VertexId u) const;
};
```

- 顶点编号为 `[0,n)`，边编号为 `[0,m)`。边按成功添加的先后编号，等于边集数组下标。输入、库和输出共用同一套编号。数量须能用 `int` 表示，分配和算术前检查范围。
- 顶点数独立于边集。保留孤立点，允许零图（零个顶点）及有顶点的空图（零条边）。零图没有合法搜索起点。依赖非零图的算法需明确前提。
- 无权图使用两参数加边，内部权值为 1。赋权图使用三参数加边，允许零权和负权。混用两种接口视为非法参数。首版仅支持整数，算法负责校验权值限制、累加范围和溢出。
- 加点、加边返回新编号，已有编号保持有效。引用和 `span` 借用图的存储，图发生修改后应重新获取。先前的计算结果只描述计算时的图。

## 3. 边集、邻接表和矩阵

每条边在 `edges_` 中只存一份。邻接表保存邻点与边编号，按加边顺序遍历，权值由 `edge(id)` 读取。保留自环和重边，不能按端点自动去重。提供 `has_self_loop`、`has_parallel_edges`、`is_simple` 等独立判定函数。

| 图类型 | `adj(u)` | 自环 | 度数 |
| --- | --- | --- | --- |
| 无向图 | 每条边在两个端点各记一项，共享同一边编号 | 在同一个表中记两项 | `degree(u)` 等于邻接项数 |
| 有向图 | 返回出邻接表，另存入邻接表 | 出表、入表各记一项 | 出度、入度分别取表长，总度为两者之和 |

有向弧 `u → v` 在 `out_adj(u)` 记 `{v,id}`，在 `in_adj(v)` 记 `{u,id}`。`to` 在入表中表示弧尾。反向弧与原弧相互独立。无向图只分配一套邻接表，入出方向专用接口仅用于有向图。通用遍历使用 `adj(u)`。

例如依次添加无向边 `(0,1)`、`(0,1)`、`(1,1)`，得到 3 条边，两个顶点的度分别为 2 和 4。求割边的 DFS 应跳过到达当前点的那条父边，另一条平行边仍须处理。只比较父顶点会漏掉这条回边。

图占用 $O(n+m)$ 空间。加点、加边均摊 $O(1)$，按编号取边和查询度数为 $O(1)$。扫描邻接表判相邻的最坏时间为 $O(d(u))$，有向图沿出弧扫描时用出度代替。

邻接矩阵和关联矩阵按需生成。无向图的邻接矩阵按重数计数，对角线上每个自环贡献 2。关联矩阵每列对应一个边编号，自环在所属顶点处记 2。按稠密数组构造两种矩阵分别需要 $O(n^2+m)$ 和 $O(nm+n+m)$ 时间。赋权算法使用的距离矩阵单独构造，零权边与不相邻必须可区分。

## 4. 图运算与算法状态

加点和加边可原地执行。删除点、删除边和构造导出子图均返回新图，原图不变。新图按原编号升序连续编号。需要追踪来源时用 `SubgraphResult` 携带新图及顶点、边各自的双向编号映射，未保留的元素在旧到新映射中记为 `-1`。

删边保留所有顶点，包括新产生的孤立点。边导出子图只保留所选边及其端点。删点同时移除关联边。批量删除可在一次 $O(n+m)$ 的重建中完成。

求解算法通过公共接口读取 `const Graph&`。遍历标记、父边、匹配状态等按调用独立分配。临时删边或删点可用有效性标记，后续的度数和连通性计算须同步忽略已删元素。复杂修改使用工作副本或专用结构，如剩余网络。

## 5. 算法和结果

结构操作由 `Graph` 负责，算法对外提供独立函数。复杂算法可以在实现文件里使用求解器类封装多个子过程。相同问题的不同解法共用结果类型，库不读写标准流。

| 问题或情形 | 库的处理约定 |
| --- | --- |
| 判定 | 返回 `bool`，判定为假是正常结果 |
| 构造 | 返回解对象，可能无解时使用 `std::optional<T>`。迹需保留顶点和边的顺序 |
| 优化 | 返回目标值及对应的解。例如 Prim 和 Kruskal 共用 `MSTResult` |
| 分析 | 返回可复用的结果对象，例如 BFS 的距离、父顶点、遍历序列及路径查询 |
| 不可达 | 使用独立状态或可选值，不能与合法距离混淆 |
| 合法空结果 | 返回空容器。例如没有割边时返回空边集 |
| 非法输入 | 类型或前提错误用 `std::invalid_argument`，编号越界用 `std::out_of_range`，计算溢出用 `std::overflow_error` |

例如，向无向最小生成树算法传入有向图是参数错误。合法但不连通的赋权无向图没有生成树，返回 `std::nullopt`。单顶点图具有权值为 0、边集为空的生成树。

## 6. 命令行协议

根目录的 `run.sh` 按脚本所在目录定位项目，通过 Make 增量构建，构建过程不读取用例输入，日志写入标准错误。构建失败时停止，成功后原样转发参数、标准输入和退出码。C++ CLI 统一注册命令，支持 `--list`、`--help` 和 `<命令> --help`。

### 输入

一次调用从标准输入读取一个用例。普通边表首行是非负整数 `n m`，随后恰好 `m` 行。无权边写作 `u v`，赋权边写作 `u v w`。行内字段以空白分隔，允许末尾空白。拒绝缺失或多余的字段、越界编号和无法表示的整数。

命令确定必需的图类型。可接受多种类型时，默认无向、无权，通过 `--directed` 和 `--weighted` 选择其他类型。算法参数如 `--source 0` 单独传入。未知或冲突参数报错。矩阵输入按课堂需要另行扩展。

### 输出和退出码

默认使用便于比对的纯文本。标准输出只含结果，字段以单个空格分隔，每行以换行结束。判定输出 `YES` 或 `NO`，无解输出 `NO_SOLUTION`，不可达的距离位置输出 `INF`。最短路算法检测到负圈时单独输出 `NEGATIVE_CYCLE`。序列、构造解、优化解的字段顺序及空结果表示在各命令的 README 条目中明确。帮助和列表可以直接向标准输出写说明。

| 退出码 | 含义 |
| --- | --- |
| `0` | 正常求解，包括判定为假、无解、不可达和检测到负圈 |
| `1` | 命令、参数、用例格式或算法前提错误 |
| `2` | 构建失败、计算溢出或其他执行错误 |

错误诊断仅写标准错误，不能输出部分解。脚本将构建失败统一映射为 `2`。

## 7. 每轮交付与测试

1. 按周历板块核对课堂清单，确定本轮范围，区分课内算法、教材补充和可选扩展。先说明图类型、输入输出、不变量或正确性依据、时间与空间复杂度。
2. 同步交付库接口、CLI 命令、测试和 README。按算法记录进度，注明精确、近似或启发式性质、适用规模、前提、失败行为和可复制的示例。
3. 测试典型图、零图、空图、孤立点、重边、自环、非连通图、非法输入及重复调用。按算法补充权值边界、无解和不可达等情形。多解验证合法性和目标值，仅在规定唯一顺序时比较固定序列。
4. 在干净环境中从仓库根目录构建并运行测试，逐条复跑 README 命令，再用至少一个自构造的外部用例检查标准输出、标准错误和退出码。
