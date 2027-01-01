# 图的基本操作

[返回算法索引](../../README.md#算法索引) · [公共接口](../../include/ps3/graph.h) · [源码](../../src/core/) · [测试](../../tests/core/) · [课程索引](../course.md)

示例从仓库根目录运行，通用边表和参数见[输入输出](../../README.md#输入输出)。

## 3-1 图的基本概念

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
printf '2 2\n0 1\n1 0\n' | ./run.sh is-simple -d
```

**有向赋权图**　[输入文件](../../examples/directed_weighted.in) 含零权弧、负权弧、自环和孤立点。度数与权值无关。

```bash
./run.sh degrees -dw < examples/directed_weighted.in
```

预期输出见 [directed_weighted.out](../../examples/directed_weighted.out)。顶点 1 的自环同时贡献 1 个出度和 1 个入度。

```text
0 2 1 1
1 5 2 3
2 1 1 0
3 0 0 0
```

图对象的增点、加边和查询见 [C++ 手册](../api.md)。性质判定声明见 [properties.h](../../include/ps3/properties.h)。
