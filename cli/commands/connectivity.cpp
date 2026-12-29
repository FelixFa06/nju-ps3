#include "undirected.h"
#include "ps3/connectivity.h"

#include <ostream>

namespace ps3::cli {

void check_connected(Arguments args, std::istream& input, std::ostream& out) {
    out << (is_connected(read_undirected(args, input)) ? "YES\n" : "NO\n");
}

void check_pair(Arguments args, std::istream& input, std::ostream& out) {
    const auto options = parse(args, Parameters::Pair);
    const auto g = read_graph(input, options.graph);
    out << (connected(g, options.source, options.target) ? "YES\n" : "NO\n");
}

void components(Arguments args, std::istream& input, std::ostream& out) {
    for (const auto& group : ps3::components(read_undirected(args, input))) {
        print_sequence(out, group);
    }
}

void cut_vertices(Arguments args, std::istream& input, std::ostream& out) {
    print_sequence(out, dfscv(read_undirected(args, input)).cut_vertices);
}

void cut_edges(Arguments args, std::istream& input, std::ostream& out) {
    print_sequence(out, dfscv(read_undirected(args, input)).cut_edges);
}

void blocks(Arguments args, std::istream& input, std::ostream& out) {
    for (const auto& block : dfsblk(read_undirected(args, input))) {
        out << block.vertices.size();
        for (auto u : block.vertices) out << ' ' << u;
        out << ' ' << block.edges.size();
        for (auto id : block.edges) out << ' ' << id;
        out << '\n';
    }
}

void run_edge_connectivity(Arguments args, std::istream& input, std::ostream& out) {
    out << edge_connectivity(read_undirected(args, input)) << '\n';
}

void run_vertex_connectivity(Arguments args, std::istream& input, std::ostream& out) {
    out << vertex_connectivity(read_undirected(args, input)) << '\n';
}

void run_scc(Arguments args, std::istream& input, std::ostream& out) {
    const auto result = dfsscc(read_graph(input, parse_graph_options(args)));
    for (const auto& group : result.components) print_sequence(out, group);
}

void check_strongly_connected(Arguments args, std::istream& input, std::ostream& out) {
    const auto g = read_graph(input, parse_graph_options(args));
    out << (is_strongly_connected(g) ? "YES\n" : "NO\n");
}

void run_strong_orientation(Arguments args, std::istream& input, std::ostream& out) {
    const auto result = strong_orientation(read_undirected(args, input));
    if (!result) {
        out << "NO_SOLUTION\n";
        return;
    }
    out << result->vertex_count() << ' ' << result->edge_count() << '\n';
    for (const auto& e : result->edges()) {
        out << e.u << ' ' << e.v;
        if (result->is_weighted()) out << ' ' << e.weight;
        out << '\n';
    }
}

}  // namespace ps3::cli
