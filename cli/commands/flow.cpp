#include "undirected.h"
#include "ps3/flow.h"

#include <ostream>
#include <stdexcept>

namespace ps3::cli {
namespace {

FlowNetwork read_network(Arguments args, std::istream& input) {
    VertexId source, sink;
    const auto options = parse_graph_options(args, &source, &sink);
    if (options.direction != Direction::Directed || options.mode != WeightMode::Weighted) {
        throw std::invalid_argument("流网络需要 --directed 和 --weighted");
    }
    return FlowNetwork(read_graph(input, options), source, sink);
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

}  // namespace ps3::cli
