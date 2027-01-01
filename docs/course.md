# 课程索引

[返回首页](../README.md) · [算法索引](../README.md#算法索引)

CH 指程龚《图论与算法》（2024），TC 指《算法导论》第 3 版。各模块的教材编号、例题、补充内容和实现差异见下面的链接。

按[《2025级第三论域安排》学习周历](http://cslabcms.nju.edu.cn/problem_solving/index.php?title=2025级第三论域安排&oldid=5621)的论题和阅读材料排列。日期取论题所在周，跨周的 OJ 练习按内容归入相应板块。

| 板块 | 日期 | 论题 | 阅读材料 | CH 书页 / PDF 页 | 对应模块 |
| --- | --- | --- | --- | --- | --- |
| 3-1 | 8.24–8.28 | 图的基本概念 | CH 第 1 章 | 1 / 20 | [core](algorithms/core.md) |
| 3-2 | 8.31–9.4 | 连通和遍历 | CH 第 2 章 | 12 / 31 | [traversal](algorithms/traversal.md) · [connectivity](algorithms/connectivity.md) |
| 3-3 | 9.7–9.11 | 圈和遍历 | CH 第 3 章 | 30 / 49 | [traversal](algorithms/traversal.md) |
| 3-4 | 9.14–9.18 | 连通度 | CH 第 4 章 | 46 / 65 | [connectivity](algorithms/connectivity.md) |
| 3-5 | 9.21–9.25 | 匹配 | CH 第 5 章 | 57 / 76 | [matching](algorithms/matching.md) |
| 3-6 | 9.28–10.2 | 单源最短路 | CH §6.1、TC 第 24 章 | 71 / 90 | [shortest_paths](algorithms/shortest_paths.md) |
| 3-7 | 10.12–10.16 | 多源最短路 | TC 第 25 章 | — | [shortest_paths](algorithms/shortest_paths.md) |
| 3-8 | 10.19–10.23 | 最小生成树和赋权欧拉图 | CH §6.2、§6.3 | 71 / 90 | [mst](algorithms/mst.md) · [traversal](algorithms/traversal.md) |
| 3-9 | 10.26–10.30 | 有向图 | CH §7.1–§7.4 | 92 / 111 | [connectivity](algorithms/connectivity.md) |
| 3-10 | 11.2–11.6 | 流网络和最大流 | CH §7.5 | 92 / 111 | [flow](algorithms/flow.md) · [connectivity](algorithms/connectivity.md) · [matching](algorithms/matching.md) |
| 3-11 | 11.9–11.13 | 独立、覆盖和支配 | CH 第 8 章 | 114 / 133 | [graph_sets](algorithms/graph_sets.md) |
| 3-12 | 11.16–11.20 | 染色 | CH 第 9 章 | 132 / 151 | [coloring](algorithms/coloring.md) |
| 3-13 | 11.23–11.27 | 平面 | CH 第 10 章 | 150 / 169 | [planarity](algorithms/planarity.md) |

CH 的 PDF 页码从文件首页计为 1。10.5–10.9 没有新论题。3-7 的 OJ 另列 CH 练习 6.1、6.2，并点名实现 Floyd–Warshall 和 Johnson。

## 各板块实现范围

- **3-1 图的基本概念**　Graph、度数、自环、重边、简单图。保留基础接口，暂不扩展图的集合运算。
- **3-2 连通和遍历**　DFS、DFSCV、BFS。包括连通分支、割边、最短路还原。
- **3-3 圈和遍历**　DFSBpt、Fleury、Hierholzer、树和森林判定。暂不含哈密尔顿图求解和 TSP。
- **3-4 连通度**　DFSBlk 求块、点连通度、边连通度。连通度通过 3-10 的 Dinic 计算。块-割点图（练习 4.3）暂未实现。
- **3-5 匹配**　匈牙利算法、霍普克罗夫特-卡普算法、最大流归约、花算法。求最大匹配，直接由结果判断是否存在完美匹配。
- **3-6 单源最短路**　Bellman–Ford、DAG 最短路、Dijkstra。求从一个源点到各顶点的距离，可还原路径。
- **3-7 多源最短路**　Floyd–Warshall、Johnson。求所有有序顶点对的距离，可还原路径。
- **3-8 最小生成树和赋权欧拉图**　Prim、Kruskal、Edmonds–Johnson。含最优邮递路线及内部的带权花算法。
- **3-9 有向图**　强连通定向、Tarjan（DFSSCC）、强连通判定。保留定向前的边号，输出可直接交给有向图命令。
- **3-10 流网络和最大流**　Ford–Fulkerson、Edmonds–Karp、Dinic、最小源汇割。支持非负整数容量，按原弧号返回流量。
- **3-11 独立、覆盖和支配**　边独立、边覆盖、边支配、点独立、点覆盖、点支配。边独立和边覆盖精确求解，其余四项返回近似解。
- **3-12 染色**　DCEC、Misra–Gries、贪心点染色。二分图边染色最优，一般图边染色与点染色至多 Δ+1 色。
- **3-13 平面**　DMP 可平面性判定。通过块分解支持非连通图和含割点的简单图。
