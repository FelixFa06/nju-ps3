#include "commands.h"
#include "input.h"
#include "ps3/properties.h"

#include <ostream>

namespace ps3::cli {

void degrees(Arguments args, std::istream& input, std::ostream& output) {
    const auto graph = read_graph(input, parse_graph_options(args));
    for (VertexId u = 0; u < graph.vertex_count(); ++u) {
        output << u << ' ' << graph.degree(u);
        if (graph.is_directed()) {
            output << ' ' << graph.out_degree(u) << ' ' << graph.in_degree(u);
        }
        output << '\n';
    }
}

void check_self_loop(Arguments args, std::istream& input, std::ostream& output) {
    const auto graph = read_graph(input, parse_graph_options(args));
    output << (has_self_loop(graph) ? "YES\n" : "NO\n");
}

void check_parallel_edges(Arguments args, std::istream& input, std::ostream& output) {
    const auto graph = read_graph(input, parse_graph_options(args));
    output << (has_parallel_edges(graph) ? "YES\n" : "NO\n");
}

void check_simple(Arguments args, std::istream& input, std::ostream& output) {
    const auto graph = read_graph(input, parse_graph_options(args));
    output << (is_simple(graph) ? "YES\n" : "NO\n");
}

}  // namespace ps3::cli
