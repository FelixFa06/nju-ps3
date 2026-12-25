# 问题求解（三）· 图算法库

本项目是《问题求解（三）》课程大作业，使用 C++20 实现可复用的图算法库。可以在 C++ 中链接静态库，也可以用 `run.sh` 从标准输入传入一个测试用例。

**当前进度**　已实现 `Graph`、度数查询、自环判定、重边判定和简单图判定。构建、命令行、测试和示例均可运行。教材算法尚未接入，文末索引用于复习。架构约定见[设计决议](docs/design.md)。

## 快速运行

目标环境为 WSL Ubuntu 26.04，使用 GCC、GNU Make、GNU Binutils 和 Bash。核心库仅依赖 C++ 标准库。若缺少工具，在 Ubuntu 下执行 `sudo apt update && sudo apt install build-essential git`。

从仓库根目录运行以下命令。`run.sh` 会自动增量构建，可以直接用于验收。

```bash
./run.sh --list
./run.sh degrees < examples/undirected.in
```

第一条命令列出下表中的四个命令名，每行一个。第二条命令读取两条平行边 `(0,1)`、一个自环 `(1,1)` 和孤立点 2，输出应与 [undirected.out](examples/undirected.out) 一致。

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

通用格式为 `./run.sh <命令> [--directed] [--weighted] < 文件`。也可使用管道。四个命令都支持以下约定。

- 默认无向、无权。`--directed` 指定有向图，`--weighted` 指定赋权图，两个开关可以组合，每个至多出现一次。
- 首行是非负十进制整数 `n m`，随后恰好 `m` 行边。无权边写 `u v`，赋权边写 `u v w`。字段用空白分隔，允许行尾和文件末尾空白。缺字段、多字段、边表中的空行、多余数据和越界整数均报错。
- 顶点从 0 到 `n-1`，边按输入顺序从 0 到 `m-1`。`n` 和 `m` 均不超过 `INT_MAX`，实际规模受可用内存限制。权值为有符号 `long long`，可为零或负数。允许自环、重边和孤立点。
- 结果是精确值。判定输出 `YES` 或 `NO`。度数按顶点编号升序输出，字段用单个空格分隔，每行以换行结束。零图 `0 0` 的度数输出为零行，两个存在性判定为 `NO`，简单图判定为 `YES`。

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

### 错误和退出码

标准输出只含结果、帮助或命令列表。构建日志和错误诊断写入标准错误。输入或计算出错时不输出部分解。脚本从自身所在目录构建项目，输入文件路径由调用者所在目录解析。

| 退出码 | 含义 |
| --- | --- |
| `0` | 正常返回，包括判定为 `NO`。后续算法的无解 `NO_SOLUTION` 和不可达 `INF` 也属于正常结果 |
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
- `make test` 自动构建并运行 `build/test_runner` 和 [命令行测试](tests/cli.sh)，任一失败返回非零。测试覆盖图结构、重复调用、整数边界、输入校验、输出和退出码，也会从其他目录调用 `run.sh` 并模拟构建失败。
- `make debug` 在 `build/debug/` 生成带调试信息和标准库断言的静态库、CLI 和测试程序，与默认构建分开。

## 在 C++ 中使用

包含 [ps3/ps3.h](include/ps3/ps3.h) 即可访问公共接口。从根目录运行以下完整示例，预期输出 `4 1`，分别表示顶点 1 的度和存在重边。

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

下表按程龚《图论与算法》（清华大学出版社）整理。页码均为章首页，PDF 页码从文件首页计为 1。复习主题用于定位教材，实际交付范围以课堂所学为准。

| 章 | 章名 | 书页 | PDF 页 | 复习主题 |
| --- | --- | ---: | ---: | --- |
| 1 | 图的基本概念 | 1 | 20 | 图的表示、关系和运算 |
| 2 | 连通和遍历 | 12 | 31 | DFS、割点与割边、BFS 与距离 |
| 3 | 圈和遍历 | 30 | 49 | 圈与树、二分图、欧拉图、哈密尔顿图 |
| 4 | 连通度 | 46 | 65 | 块、割集与连通度 |
| 5 | 匹配 | 57 | 76 | 最大匹配、完美匹配 |
| 6 | 赋权图 | 71 | 90 | 距离、最小生成树、赋权欧拉图与赋权哈密尔顿图 |
| 7 | 有向图 | 92 | 111 | 有向图的表示、连通与距离、流网络与最大流 |
| 8 | 独立、覆盖和支配 | 114 | 133 | 边与顶点的独立、覆盖和支配 |
| 9 | 染色 | 132 | 151 | 边染色、顶点染色 |
| 10 | 平面 | 150 | 169 | 可平面图、面的染色 |
