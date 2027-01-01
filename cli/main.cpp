#include "commands.h"

#include <iomanip>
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
constexpr std::string_view flow_flags = "--directed --weighted --source S --target T";

constexpr Command core_commands[] = {
    {"degrees", graph_flags, "逐行输出顶点编号、总度，有向图再输出出度、入度", degrees, "< examples/undirected.in"},
    {"has-self-loop", graph_flags, "判定是否存在自环", check_self_loop, "< examples/undirected.in"},
    {"has-parallel-edges", graph_flags, "判定是否存在重边，有向图区分方向", check_parallel_edges, "< examples/undirected.in"},
    {"is-simple", graph_flags, "判定是否既无自环又无重边", check_simple, "< examples/undirected.in"},
};

constexpr Command traversal_commands[] = {
    {"dfs", "--source S [--weighted]", "输出从 S 出发的 DFS 访问序列", run_dfs, "-s 0 < examples/traversal.in"},
    {"bfs", "--source S", "逐行输出顶点编号和无权距离，不可达为 INF", run_bfs, "-s 0 < examples/traversal.in"},
    {"bfs-path", "--source S --target T", "输出一条无权最短路的顶点，不可达为 INF", bfs_path, "-s 4 -t 2 < examples/traversal.in"},
    {"is-tree", undirected_flags, "判定是否为树", check_tree, "< examples/traversal.in"},
    {"is-forest", undirected_flags, "判定是否为森林", check_forest, "< examples/traversal.in"},
    {"is-bipartite", undirected_flags, "判定是否为二分图", check_bipartite, "< examples/traversal.in"},
    {"bipartition", undirected_flags, "分两行输出二划分 X 和 Y，无解为 NO_SOLUTION", bipartition, "< examples/traversal.in"},
    {"has-euler-trail", undirected_flags, "判定是否有欧拉迹（含回路）", check_euler_trail, "< examples/traversal.in"},
    {"has-euler-circuit", undirected_flags, "判定是否有欧拉回路", check_euler_circuit, "< examples/traversal.in"},
    {"fleury", euler_flags, "弗勒里法输出顶点、边号两行，--circuit 只求回路", run_fleury, "--circuit < examples/circuit.in"},
    {"hierholzer", euler_flags, "希尔霍尔策法输出顶点、边号两行，--circuit 只求回路", run_hierholzer, "--circuit < examples/circuit.in"},
    {"edmonds-johnson", undirected_flags, "非负权最优邮递路线，输出权和、顶点、原边号三行，无解为 NO_SOLUTION", run_edmonds_johnson, "-w < examples/postman.in"},
};

constexpr Command connectivity_commands[] = {
    {"is-connected", undirected_flags, "判定全图是否连通", check_connected, "< examples/connectivity.in"},
    {"are-connected", "--source S --target T [--weighted]", "判定 S 和 T 是否连通", check_pair, "-s 0 -t 4 < examples/traversal.in"},
    {"components", undirected_flags, "每行输出一个连通分支的顶点", components, "< examples/connectivity.in"},
    {"cut-vertices", undirected_flags, "输出割点编号", cut_vertices, "< examples/traversal.in"},
    {"cut-edges", undirected_flags, "输出割边的原边号", cut_edges, "< examples/traversal.in"},
    {"blocks", undirected_flags, "每行输出一个块的顶点数、顶点、边数、原边号，不允许自环", blocks, "< examples/blocks.in"},
    {"edge-connectivity", undirected_flags, "输出全图的边连通度，忽略权值", run_edge_connectivity, "< examples/connectivity.in"},
    {"vertex-connectivity", undirected_flags, "输出全图的点连通度，忽略权值", run_vertex_connectivity, "< examples/connectivity.in"},
    {"strong-orientation", undirected_flags, "按原边号输出强连通定向的完整有向边表，无解为 NO_SOLUTION", run_strong_orientation, "< examples/orientation.in"},
    {"scc", "--directed [--weighted]", "Tarjan 算法，每行输出一个强连通分支的顶点", run_scc, "-d < examples/scc.in"},
    {"is-strongly-connected", "--directed [--weighted]", "判定有向图是否强连通", check_strongly_connected, "-d < examples/scc.in"},
};

constexpr Command matching_commands[] = {
    {"hungarian", undirected_flags, "匈牙利算法求二分图最大匹配，分两行输出匹配数和原边号，忽略权值", run_hungarian, "< examples/matching.in"},
    {"hopcroft-karp", undirected_flags, "HK 算法求二分图最大匹配，分两行输出匹配数和原边号，忽略权值", run_hopcroft_karp, "< examples/matching.in"},
    {"flow-matching", undirected_flags, "最大流求二分图最大匹配，分两行输出匹配数和原边号，忽略权值", run_flow_matching, "< examples/matching.in"},
    {"blossom", undirected_flags, "花算法求无自环图最大匹配，分两行输出匹配数和原边号，忽略权值", run_blossom, "< examples/blossom.in"},
};

constexpr Command shortest_paths_commands[] = {
    {"bellman-ford", source_flags, "输出顶点编号和距离，源点可达负圈时输出 NEGATIVE_CYCLE", run_bellman_ford, "-dw -s 0 < examples/shortest_paths.in"},
    {"dag-sssp", "--source S --directed [--weighted]", "仅限有向无圈图，输出顶点编号和距离", run_dag_sssp, "-dw -s 0 < examples/shortest_paths.in"},
    {"dijkstra", source_flags, "要求非负权，输出顶点编号和距离", run_dijkstra, "-w -s 0 < examples/mst.in"},
    {"floyd-warshall", graph_flags, "输出距离矩阵，有负圈时输出 NEGATIVE_CYCLE", run_floyd_warshall, "-dw < examples/shortest_paths.in"},
    {"johnson", graph_flags, "输出距离矩阵，有负圈时输出 NEGATIVE_CYCLE", run_johnson, "-dw < examples/shortest_paths.in"},
};

constexpr Command mst_commands[] = {
    {"prim", undirected_flags, "普里姆算法，输出最小生成树权和、原边号两行，无解为 NO_SOLUTION", run_prim, "-w < examples/mst.in"},
    {"kruskal", undirected_flags, "克鲁斯克尔算法，输出最小生成树权和、原边号两行，无解为 NO_SOLUTION", run_kruskal, "-w < examples/mst.in"},
};

constexpr Command flow_commands[] = {
    {"ford-fulkerson", flow_flags, "DFS 增广，分两行输出最大流值和按原弧号排列的流量", run_ford_fulkerson, "-dw -s 0 -t 5 < examples/flow.in"},
    {"edmonds-karp", flow_flags, "BFS 增广，分两行输出最大流值和按原弧号排列的流量", run_edmonds_karp, "-dw -s 0 -t 5 < examples/flow.in"},
    {"dinic", flow_flags, "分层求阻塞流，分两行输出最大流值和按原弧号排列的流量", run_dinic, "-dw -s 0 -t 5 < examples/flow.in"},
    {"min-cut", flow_flags, "分三行输出最小割容量、源侧顶点和割中原弧号", run_min_cut, "-dw -s 0 -t 5 < examples/flow.in"},
};

constexpr Command graph_sets_commands[] = {
    {"edge-independent", undirected_flags, "简单图最大匹配，输出边独立数和原边号", run_edge_independent, "< examples/graph_sets.in"},
    {"edge-cover", undirected_flags, "简单图最小边覆盖，输出边覆盖数和原边号，有孤立点时输出 NO_SOLUTION", run_edge_cover, "< examples/graph_sets.in"},
    {"edge-dominate", undirected_flags, "简单图边支配的 2-近似，输出集合大小和原边号", run_edge_dominate, "< examples/graph_sets.in"},
    {"vertex-independent", undirected_flags, "简单图点独立的最小度贪心近似，输出集合大小和顶点编号", run_vertex_independent, "< examples/graph_sets.in"},
    {"vertex-cover", undirected_flags, "简单图点覆盖的 2-近似，输出集合大小和顶点编号", run_vertex_cover, "< examples/graph_sets.in"},
    {"vertex-dominate", undirected_flags, "简单图点支配的贪心近似，输出集合大小和顶点编号", run_vertex_dominate, "< examples/graph_sets.in"},
};

constexpr Command coloring_commands[] = {
    {"dcec", undirected_flags, "简单二分图最优边染色，输出颜色数和按原边号排列的颜色", run_dcec, "< examples/bipartite_coloring.in"},
    {"misra-gries", undirected_flags, "简单图至多 Δ+1 色边染色，输出颜色数和按原边号排列的颜色", run_misra_gries, "< examples/coloring.in"},
    {"vertex-coloring", undirected_flags, "简单图按度降序贪心点染色，输出颜色数和按顶点编号排列的颜色", run_vertex_coloring, "< examples/coloring.in"},
};

constexpr Command planarity_commands[] = {
    {"is-planar", undirected_flags, "DMP 判定简单图是否可平面", check_planar, "< examples/planarity.in"},
};

struct Group {
    std::string_view title;
    std::span<const Command> commands;
};

constexpr Group groups[] = {
    {"图的基本操作 (core)", core_commands},
    {"遍历 (traversal)", traversal_commands},
    {"连通性 (connectivity)", connectivity_commands},
    {"匹配 (matching)", matching_commands},
    {"最短路 (shortest_paths)", shortest_paths_commands},
    {"最小生成树 (mst)", mst_commands},
    {"流网络与最大流 (flow)", flow_commands},
    {"独立、覆盖和支配 (graph_sets)", graph_sets_commands},
    {"染色 (coloring)", coloring_commands},
    {"可平面性 (planarity)", planarity_commands},
};

bool is_help(std::string_view arg) {
    return arg == "--help" || arg == "-h";
}

void print_options(std::ostream& out, std::string_view usage) {
    if (usage.find("--directed") != usage.npos) out << "  -d, --directed    有向图\n";
    if (usage.find("--weighted") != usage.npos) out << "  -w, --weighted    赋权图，每行边追加整数权值\n";
    if (usage.find("--source") != usage.npos) out << "  -s, --source S    源点编号\n";
    if (usage.find("--target") != usage.npos) out << "  -t, --target T    目标点或汇点编号\n";
    if (usage.find("--circuit") != usage.npos) out << "      --circuit     只构造欧拉回路\n";
}

void print_help(std::ostream& out) {
    out << "用法  ./run.sh <命令> [参数] < 输入文件\n"
           "      ./run.sh <命令> -h 查看约束和示例\n\n"
           "选项（按命令支持，-d 和 -w 可合写为 -dw）\n";
    print_options(out, "--directed --weighted --source --target --circuit");
    out << "  -h, --help        查看帮助\n"
           "      --list        逐行列出命令名\n";
    for (const auto& group : groups) {
        out << '\n' << group.title << '\n';
        for (const auto& cmd : group.commands) {
            out << "  " << std::left << std::setw(25) << cmd.name << cmd.description << '\n';
        }
    }
}

void print_help(std::ostream& out, const Command& cmd) {
    out << "用法  ./run.sh " << cmd.name << ' ' << cmd.usage << " < 输入文件\n"
        << "功能  " << cmd.description << "\n\n选项（方括号表示可选）\n";
    print_options(out, cmd.usage);
    out << "\n输入  首行 n m，随后 m 行 u v，顶点和边从 0 编号。";
    if (cmd.usage == flow_flags) {
        out << "每行边须追加非负整数容量，源点与汇点须不同。";
    } else if (cmd.usage.find("--directed") == cmd.usage.npos) {
        out << "仅支持无向图。";
    }
    out << "\n示例  ./run.sh " << cmd.name << ' ' << cmd.example << '\n';
}

// 展开短选项后复用各命令的校验。只有 -d 和 -w 可以组合。
std::vector<std::string_view> expand_options(Arguments args) {
    std::vector<std::string_view> result;
    for (auto arg : args) {
        if (arg.starts_with("-s") || arg.starts_with("-t")) {
            result.push_back(arg[1] == 's' ? "--source" : "--target");
            if (arg.size() > 2) result.push_back(arg.substr(2));
        } else if (arg.starts_with("-d") || arg.starts_with("-w")) {
            for (char flag : arg.substr(1)) {
                if (flag == 'd') result.push_back("--directed");
                else if (flag == 'w') result.push_back("--weighted");
                else throw std::invalid_argument("非法组合参数 " + std::string(arg));
            }
        } else {
            result.push_back(arg);
        }
    }
    return result;
}

void dispatch(Arguments args, std::istream& input, std::ostream& output) {
    if (args.empty()) throw std::invalid_argument("缺少命令，使用 --help 查看用法");
    const auto name = args.front();
    args = args.subspan(1);
    if (name == "--list" && args.empty()) {
        for (const auto& group : groups) {
            for (const auto& cmd : group.commands) output << cmd.name << '\n';
        }
        return;
    }
    if (is_help(name) && args.empty()) return print_help(output);
    for (const auto& group : groups) {
        for (const auto& cmd : group.commands) {
            if (name != cmd.name) continue;
            if (args.size() == 1 && is_help(args.front())) return print_help(output, cmd);
            return cmd.run(expand_options(args), input, output);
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
