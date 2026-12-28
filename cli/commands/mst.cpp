#include "undirected.h"
#include "ps3/mst.h"

#include <ostream>

namespace ps3::cli {
namespace {

void print_mst(std::ostream& out, const std::optional<MSTResult>& result) {
    if (!result) {
        out << "NO_SOLUTION\n";
        return;
    }
    out << result->weight << '\n';
    print_sequence(out, result->edges);
}

}  // namespace

void run_prim(Arguments args, std::istream& input, std::ostream& out) {
    print_mst(out, prim(read_undirected(args, input)));
}

void run_kruskal(Arguments args, std::istream& input, std::ostream& out) {
    print_mst(out, kruskal(read_undirected(args, input)));
}

}  // namespace ps3::cli
