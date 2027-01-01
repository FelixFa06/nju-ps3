# 架构与开发指南

[返回首页](../README.md) · [公共接口](api.md) · [测试](testing.md)

复习和交付按[课程周历的图论板块](course.md)（3-1 至 3-13）推进。程龚《图论与算法》（CH）和《算法导论》第 3 版（TC）的章节用于定位阅读材料。代码继续按功能组织，同一模块可供多个板块复用。例如 3-6 单源最短路（CH §6.1、TC 第 24 章）和 3-7 多源最短路（TC 第 25 章）共用最短路模块，CH §6.2、§6.3 归入 3-8。

## 构建与目录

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

点独立和点支配仅更新局部数组，保留原图及编号。点支配按闭邻域的新增支配数选点，已被支配的顶点仍可作为候选。

### 染色和可平面性

[染色模块](../include/ps3/coloring.h)共用 `ColoringResult`，按原边号或顶点编号返回从 1 开始的颜色。DCEC 复用 DFSBpt 和 Hopcroft–Karp，最大度匹配、欧拉划分仅供分治使用。Misra–Gries 的色表和扇只在一次调用内有效。

[可平面性判定](../src/planarity/dmp.cpp)先用 DFSBlk 分块，再在每个非平凡块内维护面边界和片段的可选面数量。只公开 `is_planar`，图对象无需保存嵌入或坐标。染色、可平面性与集合算法共用简单无向图检查。

## 图和算法状态

求解算法通过公共接口读取 `const Graph&`。遍历标记、父边、匹配状态等按调用独立分配。临时删边或删点可用有效性标记，后续的度数和连通性计算须同步忽略已删元素。复杂修改使用工作副本或专用结构，如剩余网络。

数据布局、编号、异常及返回值见 [C++ API 手册](api.md)。

## 命令行入口

根目录的 `run.sh` 按脚本所在目录定位项目，通过 Make 增量构建，构建过程不读取用例输入，日志写入标准错误。构建失败时停止，成功后原样转发参数、标准输入和退出码。C++ CLI 统一注册命令，支持 `--list`、`--help` 和 `<命令> --help`。

[命令注册表](../cli/main.cpp)按模块分组。帮助与列表使用同一份注册信息。入口先将短选项展开成长选项，再由 [通用参数解析](../cli/input.cpp) 或 [无向图参数解析](../cli/undirected.cpp) 校验。端点统一为 `--source` 和 `--target`，流网络内部保留 `source` 和 `sink`。输入与退出码遵循[运行协议](../README.md#输入输出)。

## 接入新算法

1. 在 `include/ps3/` 声明公共接口和结果类型，在 `ps3.h` 中汇总。实现放在 `src/<模块>/`，只通过公共接口访问 `const Graph&`，遍历状态由每次调用独立管理。
2. 在 [cli/commands.h](../cli/commands.h) 声明 `Handler`，在 `cli/commands/` 实现，在 [cli/main.cpp](../cli/main.cpp) 的对应分组注册命令名、用法、简介、处理函数和示例。列表和帮助会自动更新。可参考[已有命令](../cli/commands/graph.cpp)，用 [read_graph](../cli/input.h) 读取边表。算法专用参数由对应命令解析。
3. 在 `tests/<模块>/` 增加 `.cpp` 测试文件，参考[图结构测试](../tests/core/graph.cpp) 使用 `TEST`、`CHECK` 和 `CHECK_THROWS`。Make 会递归发现源文件，测试用例自动登记。补充 `tests/cli.sh`、`examples/`、README 索引和 `docs/algorithms/` 下的说明。
4. 运行 `make test`，再用新输入检查脚本输出和退出码。多解问题应检查解的合法性和目标值。
