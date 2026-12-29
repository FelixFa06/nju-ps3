#include "undirected.h"
#include "ps3/flow.h"

#include <ostream>
#include <stdexcept>
#include <string>

namespace ps3::cli {
namespace {

struct Terminals {
    std::vector<VertexId> sources, sinks;
};

Terminals parse_terminals(Arguments args, bool multi) {
    Terminals ends;
    bool directed = false, weighted = false;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const auto flag = args[i];
        if (flag == "--directed" && !directed) {
            directed = true;
        } else if (flag == "--weighted" && !weighted) {
            weighted = true;
        } else {
            const bool source = flag == (multi ? "--sources" : "--source");
            const bool sink = flag == (multi ? "--sinks" : "--sink");
            auto& ids = source ? ends.sources : ends.sinks;
            if ((!source && !sink) || !ids.empty() || ++i == args.size()) {
                throw std::invalid_argument("未知、重复或缺少值的参数 " + std::string(flag));
            }
            auto list = args[i];
            while (true) {
                const auto pos = multi ? list.find(',') : list.npos;
                ids.push_back(parse_vertex(list.substr(0, pos)));
                if (pos == list.npos) break;
                list.remove_prefix(pos + 1);
            }
        }
    }
    if (!directed || !weighted || ends.sources.empty() || ends.sinks.empty()) {
        throw std::invalid_argument("需要 --directed、--weighted 及源汇参数");
    }
    return ends;
}

constexpr GraphOptions directed_weighted{Direction::Directed, WeightMode::Weighted};

FlowNetwork read_network(Arguments args, std::istream& input) {
    const auto ends = parse_terminals(args, false);
    return FlowNetwork(read_graph(input, directed_weighted), ends.sources[0], ends.sinks[0]);
}

void print_flow(std::ostream& out, const MaxFlowResult& result) {
    out << result.value << '\n';
    for (std::size_t i = 0; i < result.flow.size(); ++i) {
        if (i) out << ' ';
        out << result.flow[i];
    }
    out << '\n';
}

}  // namespace

void run_ford_fulkerson(Arguments args, std::istream& input, std::ostream& out) {
    print_flow(out, ford_fulkerson(read_network(args, input)));
}

void run_edmonds_karp(Arguments args, std::istream& input, std::ostream& out) {
    print_flow(out, edmonds_karp(read_network(args, input)));
}

void run_dinic(Arguments args, std::istream& input, std::ostream& out) {
    print_flow(out, dinic(read_network(args, input)));
}

void run_min_cut(Arguments args, std::istream& input, std::ostream& out) {
    const auto network = read_network(args, input);
    const auto result = dinic(network);
    std::vector<VertexId> side;
    for (int u = 0; u < network.graph().vertex_count(); ++u) {
        if (result.source_side[u]) side.push_back(u);
    }
    out << result.value << '\n';
    print_sequence(out, side);
    print_sequence(out, ps3::cut_edges(network.graph(), result.source_side));
}

void run_multi_source(Arguments args, std::istream& input, std::ostream& out) {
    const auto ends = parse_terminals(args, true);
    print_flow(out, multi_source_max_flow(read_graph(input, directed_weighted), ends.sources, ends.sinks));
}

}  // namespace ps3::cli
