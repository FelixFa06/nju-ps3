#include "undirected.h"
#include "ps3/coloring.h"

#include <ostream>

namespace ps3::cli {
namespace {

void print_coloring(std::ostream& out, const ColoringResult& result) {
    out << result.color_count << '\n';
    print_sequence(out, result.color);
}

}  // namespace

void run_dcec(Arguments args, std::istream& input, std::ostream& out) {
    print_coloring(out, dcec(read_undirected(args, input)));
}

void run_misra_gries(Arguments args, std::istream& input, std::ostream& out) {
    print_coloring(out, misra_gries(read_undirected(args, input)));
}

void run_vertex_coloring(Arguments args, std::istream& input, std::ostream& out) {
    print_coloring(out, vertex_coloring(read_undirected(args, input)));
}

}  // namespace ps3::cli
