#include "undirected.h"
#include "ps3/graph_sets.h"

#include <ostream>

namespace ps3::cli {
namespace {

void print_set(std::ostream& out, std::span<const int> ids) {
    out << ids.size() << '\n';
    print_sequence(out, ids);
}

}  // namespace

void run_edge_independent(Arguments args, std::istream& input, std::ostream& out) {
    print_set(out, edge_independent(read_undirected(args, input)));
}

void run_edge_cover(Arguments args, std::istream& input, std::ostream& out) {
    const auto result = edge_cover(read_undirected(args, input));
    if (result) print_set(out, *result);
    else out << "NO_SOLUTION\n";
}

void run_edge_dominate(Arguments args, std::istream& input, std::ostream& out) {
    print_set(out, edge_dominate(read_undirected(args, input)));
}

void run_vertex_independent(Arguments args, std::istream& input, std::ostream& out) {
    print_set(out, vertex_independent(read_undirected(args, input)));
}

void run_vertex_cover(Arguments args, std::istream& input, std::ostream& out) {
    print_set(out, vertex_cover(read_undirected(args, input)));
}

void run_vertex_dominate(Arguments args, std::istream& input, std::ostream& out) {
    const auto options = parse(args, Parameters::Dominate);
    print_set(out, vertex_dominate(read_graph(input, options.graph), options.textbook));
}

}  // namespace ps3::cli
