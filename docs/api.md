# C++ API 手册

[返回首页](../README.md) · [算法与函数对照表](../README.md#算法索引) · [汇总头文件](../include/ps3/ps3.h)

## 在 C++ 中使用

包含 [ps3/ps3.h](../include/ps3/ps3.h) 即可访问公共接口。从根目录运行以下完整示例，预期输出两行。第一行 `4 1` 表示顶点 1 的度和存在重边。第二行 `1 0 3` 分别为到顶点 1 的距离、割边数和欧拉回路边数。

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

## 图对象的约定

[公共类型](../include/ps3/types.h)、[Graph 声明](../include/ps3/graph.h) 和[性质判定](../include/ps3/properties.h) 均在 `ps3` 命名空间中。

| 操作 | 说明 | 时间 |
| --- | --- | --- |
| `Graph(n, direction, mode)` | 建立 n 个顶点、0 条边的图。默认 `Direction::Undirected`、`WeightMode::Unweighted`，可指定 `Direction::Directed`、`WeightMode::Weighted` | O(n) |
| `is_directed()`、`is_weighted()`、`vertex_count()`、`edge_count()` | 查询方向、赋权模式、顶点数、边数 | O(1) |
| `add_vertex()` | 新增孤立点并返回编号 | 均摊 O(1) |
| `add_edge(u,v)`、`add_edge(u,v,w)` | 分别用于无权图和赋权图，返回新边编号。无权边内部权值为 1 | 均摊 O(1) |
| `edge(id)`、`edges()` | 按边号取只读引用或获取按边号排列的只读视图 | O(1) |
| `adj(u)`、`out_adj(u)`、`in_adj(u)` | 获取按加边顺序排列的邻接项视图。`adj` 在有向图中返回出表，后两者仅用于有向图 | O(1) |
| `degree(u)`、`out_degree(u)`、`in_degree(u)` | 查询总度、出度或入度。后两者仅用于有向图 | O(1) |

每条边只存一份，邻接项 `{to,id}` 通过 `edge(id)` 取得权值。重边判定按当前顶点标记访问过的邻点，只有同一邻点对应不同边号时才判为重边。无向图忽略端点顺序，有向图区分方向，两者都忽略权值。

新增顶点或边不改变已有编号。图修改后应重新获取引用和 `std::span`。所有查询和判定都只读图，重复调用互不影响。参数或类型错误抛出 `std::invalid_argument`，非法编号抛出 `std::out_of_range`，数量溢出抛出 `std::overflow_error`。

顶点和边编号的类型是 `VertexId`、`EdgeId`（`int`），无效编号用 `INVALID_VERTEX` 和 `INVALID_EDGE`（−1）。`Weight`、`Distance`、`Capacity`、`Cost` 均为 `long long`。有向赋权图用 `ps3::Graph g(n, ps3::Direction::Directed, ps3::WeightMode::Weighted)` 创建。

| 图类型 | `adj(u)` | 自环 | 度数 |
| --- | --- | --- | --- |
| 无向图 | 每条边在两个端点各记一项，共享同一边编号 | 在同一个表中记两项 | `degree(u)` 等于邻接项数 |
| 有向图 | 返回出邻接表，另存入邻接表 | 出表、入表各记一项 | 出度、入度分别取表长，总度为两者之和 |

有向弧 `u → v` 在 `out_adj(u)` 记 `{v,id}`，在 `in_adj(v)` 记 `{u,id}`。`to` 在入表中表示弧尾。反向弧与原弧相互独立。无向图只分配一套邻接表，入出方向专用接口仅用于有向图。通用遍历使用 `adj(u)`。

例如依次添加无向边 `(0,1)`、`(0,1)`、`(1,1)`，得到 3 条边，两个顶点的度分别为 2 和 4。求割边的 DFS 应跳过到达当前点的那条父边，另一条平行边仍须处理。只比较父顶点会漏掉这条回边。

图占用 $O(n+m)$ 空间。加点、加边均摊 $O(1)$，按编号取边和查询度数为 $O(1)$。扫描邻接表判相邻的最坏时间为 $O(d(u))$，有向图沿出弧扫描时用出度代替。

## 结果与异常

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

## 按结果查找算法

下表省略 `ps3::`。每次调用独立保存结果。点击模块名可查参数、前提、复杂度和样例。

| 模块 | 结果与访问方法 |
| --- | --- |
| [基本操作](algorithms/core.md) | `Graph` 的度数和邻接查询，另有 `is_simple(g)` 等性质判定 |
| [遍历](algorithms/traversal.md) | `DFSResult` 和 `BFSResult` 提供 `order`、`parent`，BFS 可调用 `path_to(t)`。欧拉迹和邮递路线的 `Trail`、`PostmanResult` 都保留顶点和原边号 |
| [连通性](algorithms/connectivity.md) | `dfscv` 返回 `CutResult`，`dfsblk` 返回 `vector<Block>`，`dfsscc` 返回带分支编号和分组的 `SCCResult` |
| [匹配](algorithms/matching.md) | `MatchingResult` 提供 `edges`、`mate`、`size()` 和 `is_perfect()` |
| [最短路](algorithms/shortest_paths.md) | `ShortestPaths` 提供 `distance`、`parent`、`parent_edge` 和 `path_to(t)`。`AllPairsShortestPaths` 按源点索引 |
| [最小生成树](algorithms/mst.md) | `optional<MSTResult>` 中的 `weight` 和 `edges` 表示总权及原边号 |
| [流网络](algorithms/flow.md) | `FlowNetwork` 保存原弧、容量和源汇。`MaxFlowResult` 含 `value`、`flow`、`source_side`，用 `cut_edges` 取割边 |
| [独立、覆盖和支配](algorithms/graph_sets.md) | 返回原顶点或边编号序列，`edge_cover` 使用 `optional` 表示可能无解 |
| [染色](algorithms/coloring.md) | `ColoringResult` 含 `color_count` 和按原编号索引的 `color` |
| [可平面性](algorithms/planarity.md) | `is_planar(g)` 返回 `bool`，支持含割点的图和非连通图 |

最短路的 `distance[v]` 为空表示不可达。Bellman–Ford 检出源点可达的负圈、Floyd–Warshall 或 Johnson 检出任意负圈时，最外层的 `optional` 为空。
