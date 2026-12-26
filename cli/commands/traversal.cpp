#include "commands.h"
#include "input.h"
#include "ps3/ps3.h"

#include <charconv>
#include <ostream>
#include <stdexcept>
#include <string>

namespace ps3::cli {
namespace {

enum class Parameters { None, Source, Pair, Euler };

struct Options {
    GraphOptions graph;
    VertexId source = INVALID_VERTEX;
    VertexId target = INVALID_VERTEX;
    bool circuit = false;
};

Options parse(Arguments args, Parameters params) {
    Options options;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const auto flag = args[i];
        if (flag == "--weighted" && options.graph.mode == WeightMode::Unweighted) {
            options.graph.mode = WeightMode::Weighted;
        } else if (flag == "--circuit" && params == Parameters::Euler && !options.circuit) {
            options.circuit = true;
        } else if ((flag == "--source" && (params == Parameters::Source || params == Parameters::Pair))
                   || (flag == "--target" && params == Parameters::Pair)) {
            auto& id = flag == "--source" ? options.source : options.target;
            if (id != INVALID_VERTEX || ++i == args.size()) {
                throw std::invalid_argument("重复参数或缺少编号 " + std::string(flag));
            }
            const auto token = args[i];
            const auto end = token.data() + token.size();
            const auto result = std::from_chars(token.data(), end, id);
            if (result.ec != std::errc{} || result.ptr != end || id < 0) {
                throw std::invalid_argument("顶点编号必须为非负整数");
            }
        } else {
            throw std::invalid_argument("不支持或重复的参数 " + std::string(flag));
        }
    }
    if ((params == Parameters::Source || params == Parameters::Pair) && options.source < 0) {
        throw std::invalid_argument("缺少 --source");
    }
    if (params == Parameters::Pair && options.target < 0) {
        throw std::invalid_argument("缺少 --target");
    }
    return options;
}

Graph read_undirected(Arguments args, std::istream& input) {
    return read_graph(input, parse(args, Parameters::None).graph);
}

void print_sequence(std::ostream& out, std::span<const int> ids) {
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (i) out << ' ';
        out << ids[i];
    }
    out << '\n';
}

void print_trail(std::ostream& out, const std::optional<Trail>& trail) {
    if (!trail) {
        out << "NO_SOLUTION\n";
        return;
    }
    print_sequence(out, trail->vertices);
    print_sequence(out, trail->edges);
}

}  // namespace

void run_dfs(Arguments args, std::istream& input, std::ostream& out) {
    const auto options = parse(args, Parameters::Source);
    print_sequence(out, dfs(read_graph(input, options.graph), options.source).order);
}

void check_connected(Arguments args, std::istream& input, std::ostream& out) {
    out << (is_connected(read_undirected(args, input)) ? "YES\n" : "NO\n");
}

void check_pair(Arguments args, std::istream& input, std::ostream& out) {
    const auto options = parse(args, Parameters::Pair);
    const auto g = read_graph(input, options.graph);
    out << (connected(g, options.source, options.target) ? "YES\n" : "NO\n");
}

void components(Arguments args, std::istream& input, std::ostream& out) {
    const auto result = dfs(read_undirected(args, input));
    std::size_t begin = 0;
    for (std::size_t i = 0; i < result.order.size(); ++i) {
        if (i + 1 == result.order.size() || result.parent[result.order[i + 1]] == INVALID_VERTEX) {
            print_sequence(out, std::span(result.order).subspan(begin, i + 1 - begin));
            begin = i + 1;
        }
    }
}

void cut_vertices(Arguments args, std::istream& input, std::ostream& out) {
    print_sequence(out, dfscv(read_undirected(args, input)).cut_vertices);
}

void cut_edges(Arguments args, std::istream& input, std::ostream& out) {
    print_sequence(out, dfscv(read_undirected(args, input)).cut_edges);
}

void run_bfs(Arguments args, std::istream& input, std::ostream& out) {
    const auto options = parse(args, Parameters::Source);
    const auto g = read_graph(input, options.graph);
    const auto result = bfs(g, options.source);
    for (VertexId u = 0; u < g.vertex_count(); ++u) {
        out << u << ' ';
        if (result.distance[u]) out << *result.distance[u];
        else out << "INF";
        out << '\n';
    }
}

void shortest_path(Arguments args, std::istream& input, std::ostream& out) {
    const auto options = parse(args, Parameters::Pair);
    const auto g = read_graph(input, options.graph);
    const auto path = bfs(g, options.source).path_to(options.target);
    if (path) print_sequence(out, *path);
    else out << "INF\n";
}

void check_tree(Arguments args, std::istream& input, std::ostream& out) {
    out << (is_tree(read_undirected(args, input)) ? "YES\n" : "NO\n");
}

void check_forest(Arguments args, std::istream& input, std::ostream& out) {
    out << (is_forest(read_undirected(args, input)) ? "YES\n" : "NO\n");
}

void check_bipartite(Arguments args, std::istream& input, std::ostream& out) {
    out << (is_bipartite(read_undirected(args, input)) ? "YES\n" : "NO\n");
}

void bipartition(Arguments args, std::istream& input, std::ostream& out) {
    const auto g = read_undirected(args, input);
    const auto part = dfsbpt(g);
    if (!part) {
        out << "NO_SOLUTION\n";
        return;
    }
    std::vector<VertexId> sides[2];
    for (VertexId u = 0; u < g.vertex_count(); ++u) sides[(*part)[u]].push_back(u);
    print_sequence(out, sides[0]);
    print_sequence(out, sides[1]);
}

void check_euler_trail(Arguments args, std::istream& input, std::ostream& out) {
    out << (has_euler_trail(read_undirected(args, input)) ? "YES\n" : "NO\n");
}

void check_euler_circuit(Arguments args, std::istream& input, std::ostream& out) {
    out << (has_euler_circuit(read_undirected(args, input)) ? "YES\n" : "NO\n");
}

void run_fleury(Arguments args, std::istream& input, std::ostream& out) {
    const auto options = parse(args, Parameters::Euler);
    print_trail(out, fleury(read_graph(input, options.graph), options.circuit));
}

void run_hierholzer(Arguments args, std::istream& input, std::ostream& out) {
    const auto options = parse(args, Parameters::Euler);
    print_trail(out, hierholzer(read_graph(input, options.graph), options.circuit));
}

}  // namespace ps3::cli
