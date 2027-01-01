#include "commands.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace ps3::cli {

namespace {

constexpr std::string_view graph_flags = "[--directed] [--weighted]";
constexpr std::string_view undirected_flags = "[--weighted]";
constexpr std::string_view euler_flags = "[--weighted] [--circuit]";
constexpr std::string_view source_flags = "--source S [--directed] [--weighted]";
constexpr std::string_view flow_flags = "--directed --weighted --source S --sink T";
constexpr Command commands[] = {
    {"degrees", graph_flags, "逐行输出顶点编号、总度，有向图再输出出度、入度", degrees},
    {"has-self-loop", graph_flags, "判定是否存在自环", check_self_loop},
    {"has-parallel-edges", graph_flags, "判定是否存在重边，有向图区分方向", check_parallel_edges},
    {"is-simple", graph_flags, "判定是否既无自环又无重边", check_simple},
    {"dfs", "--source S [--weighted]", "输出从 S 出发的 DFS 访问序列", run_dfs},
    {"is-connected", undirected_flags, "判定全图是否连通", check_connected},
    {"connected", "--source S --target T [--weighted]", "判定 S 和 T 是否连通", check_pair},
    {"components", undirected_flags, "每行输出一个连通分支的顶点", components},
    {"cut-vertices", undirected_flags, "输出割点编号", cut_vertices},
    {"cut-edges", undirected_flags, "输出割边的原边号", cut_edges},
    {"blocks", undirected_flags, "每行输出一个块的顶点数、顶点、边数、原边号，不允许自环", blocks},
    {"edge-connectivity", undirected_flags, "输出全图的边连通度，忽略权值", run_edge_connectivity},
    {"vertex-connectivity", undirected_flags, "输出全图的点连通度，忽略权值", run_vertex_connectivity},
    {"bfs", "--source S", "逐行输出顶点编号和无权距离，不可达为 INF", run_bfs},
    {"shortest-path", "--source S --target T", "输出一条无权最短路的顶点，不可达为 INF", shortest_path},
    {"is-tree", undirected_flags, "判定是否为树", check_tree},
    {"is-forest", undirected_flags, "判定是否为森林", check_forest},
    {"is-bipartite", undirected_flags, "判定是否为二分图", check_bipartite},
    {"bipartition", undirected_flags, "分两行输出二划分 X 和 Y，无解为 NO_SOLUTION", bipartition},
    {"has-euler-trail", undirected_flags, "判定是否有欧拉迹（含回路）", check_euler_trail},
    {"has-euler-circuit", undirected_flags, "判定是否有欧拉回路", check_euler_circuit},
    {"fleury", euler_flags, "弗勒里法输出顶点、边号两行，--circuit 只求回路", run_fleury},
    {"hierholzer", euler_flags, "希尔霍尔策法输出顶点、边号两行，--circuit 只求回路", run_hierholzer},
    {"hungarian", undirected_flags, "匈牙利算法求二分图最大匹配，分两行输出匹配数和原边号，忽略权值", run_hungarian},
    {"hopcroft-karp", undirected_flags, "HK 算法求二分图最大匹配，分两行输出匹配数和原边号，忽略权值", run_hopcroft_karp},
    {"flow-matching", undirected_flags, "最大流求二分图最大匹配，分两行输出匹配数和原边号，忽略权值", run_flow_matching},
    {"blossom", undirected_flags, "花算法求无自环图最大匹配，分两行输出匹配数和原边号，忽略权值", run_blossom},
    {"bellman-ford", source_flags, "输出顶点编号和距离，源点可达负圈时输出 NEGATIVE_CYCLE", run_bellman_ford},
    {"dag-shortest-paths", "--source S --directed [--weighted]", "仅限有向无圈图，输出顶点编号和距离", run_dag_shortest_paths},
    {"dijkstra", source_flags, "要求非负权，输出顶点编号和距离", run_dijkstra},
    {"floyd-warshall", graph_flags, "输出距离矩阵，有负圈时输出 NEGATIVE_CYCLE", run_floyd_warshall},
    {"johnson", graph_flags, "输出距离矩阵，有负圈时输出 NEGATIVE_CYCLE", run_johnson},
    {"prim", undirected_flags, "普里姆算法，输出最小生成树权和、原边号两行，无解为 NO_SOLUTION", run_prim},
    {"kruskal", undirected_flags, "克鲁斯克尔算法，输出最小生成树权和、原边号两行，无解为 NO_SOLUTION", run_kruskal},
    {"edmonds-johnson", undirected_flags, "非负权最优邮递路线，输出权和、顶点、原边号三行，无解为 NO_SOLUTION", run_edmonds_johnson},
    {"scc", "--directed [--weighted]", "Tarjan 算法，每行输出一个强连通分支的顶点", run_scc},
    {"is-strongly-connected", "--directed [--weighted]", "判定有向图是否强连通", check_strongly_connected},
    {"strong-orientation", undirected_flags, "按原边号输出强连通定向的完整有向边表，无解为 NO_SOLUTION", run_strong_orientation},
    {"ford-fulkerson", flow_flags, "DFS 增广，分两行输出最大流值和按原弧号排列的流量", run_ford_fulkerson},
    {"edmonds-karp", flow_flags, "BFS 增广，分两行输出最大流值和按原弧号排列的流量", run_edmonds_karp},
    {"dinic", flow_flags, "分层求阻塞流，分两行输出最大流值和按原弧号排列的流量", run_dinic},
    {"min-cut", flow_flags, "分三行输出最小割容量、源侧顶点和割中原弧号", run_min_cut},
    {"edge-independent", undirected_flags, "简单图最大匹配，输出边独立数和原边号", run_edge_independent},
    {"edge-cover", undirected_flags, "简单图最小边覆盖，输出边覆盖数和原边号，有孤立点时输出 NO_SOLUTION", run_edge_cover},
    {"edge-dominate", undirected_flags, "简单图边支配的 2-近似，输出集合大小和原边号", run_edge_dominate},
    {"vertex-independent", undirected_flags, "简单图点独立的最小度贪心近似，输出集合大小和顶点编号", run_vertex_independent},
    {"vertex-cover", undirected_flags, "简单图点覆盖的 2-近似，输出集合大小和顶点编号", run_vertex_cover},
    {"vertex-dominate", "[--weighted] [--textbook]", "简单图点支配的贪心近似，输出集合大小和顶点编号，--textbook 按 CH 8.5 选点", run_vertex_dominate},
    {"dcec", undirected_flags, "简单二分图最优边染色，输出颜色数和按原边号排列的颜色", run_dcec},
    {"misra-gries", undirected_flags, "简单图至多 Δ+1 色边染色，输出颜色数和按原边号排列的颜色", run_misra_gries},
    {"vertex-coloring", undirected_flags, "简单图按度降序贪心点染色，输出颜色数和按顶点编号排列的颜色", run_vertex_coloring},
    {"is-planar", undirected_flags, "DMP 判定简单图是否可平面", check_planar},
};

void dispatch(Arguments args, std::istream& input, std::ostream& output) {
    if (args.empty()) {
        throw std::invalid_argument("缺少命令，使用 --help 查看用法");
    }
    const auto name = args.front();
    args = args.subspan(1);
    if (name == "--list" && args.empty()) {
        for (const auto& command : commands) {
            output << command.name << '\n';
        }
        return;
    }
    if (name == "--help" && args.empty()) {
        output << "用法  ./run.sh <命令> [参数] < 输入文件\n"
                  "      ./run.sh --list | --help | <命令> --help\n";
        for (const auto& command : commands) {
            output << "  " << command.name << "  " << command.description << '\n';
        }
        return;
    }
    for (const auto& command : commands) {
        if (name == command.name) {
            if (args.size() == 1 && args.front() == "--help") {
                output << "用法  ./run.sh " << name << ' ' << command.usage << '\n'
                       << command.description << '\n'
                       << "标准输入首行 n m，随后 m 行 u v，顶点和边从 0 编号。\n";
                if (command.usage.starts_with("--directed --weighted")) {
                    output << "必须指定 --directed 和 --weighted，每行边追加非负整数容量，源和汇必须不同。\n";
                    return;
                }
                if (command.usage.find("--directed") != std::string_view::npos) {
                    output << "--directed 指定有向图。";
                } else {
                    output << "仅支持无向图。";
                }
                if (command.usage.find("--weighted") != std::string_view::npos) {
                    output << "--weighted 指定赋权图，每行边追加整数权值 w。";
                }
                output << '\n';
            } else {
                command.run(args, input, output);
            }
            return;
        }
    }
    throw std::invalid_argument("未知命令或用法错误 " + std::string(name));
}

}  // namespace
}  // namespace ps3::cli

int main(int argc, char* argv[]) {
    try {
        std::ios::sync_with_stdio(false);
        std::cin.tie(nullptr);
        const std::vector<std::string_view> args(argv + 1, argv + argc);
        // 在命令成功结束后统一写出，避免输入或计算错误留下部分解。
        std::ostringstream result;
        result.exceptions(std::ios::badbit | std::ios::failbit);
        ps3::cli::dispatch(args, std::cin, result);
        std::cout << result.view() << std::flush;
        if (!std::cout) {
            throw std::runtime_error("写入结果失败");
        }
        return 0;
    } catch (const std::invalid_argument& e) {
        std::cerr << "输入错误  " << e.what() << '\n';
        return 1;
    } catch (const std::out_of_range& e) {
        std::cerr << "编号错误  " << e.what() << '\n';
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "执行错误  " << e.what() << '\n';
        return 2;
    }
}
