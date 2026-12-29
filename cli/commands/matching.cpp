#include "undirected.h"
#include "ps3/matching.h"

#include <ostream>

namespace ps3::cli {
namespace {

void print_matching(std::ostream& out, const MatchingResult& result) {
    out << result.size() << '\n';
    print_sequence(out, result.edges);
}

}  // namespace

void run_hungarian(Arguments args, std::istream& input, std::ostream& out) {
    print_matching(out, hungarian(read_undirected(args, input)));
}

void run_hopcroft_karp(Arguments args, std::istream& input, std::ostream& out) {
    print_matching(out, hopcroft_karp(read_undirected(args, input)));
}

void run_flow_matching(Arguments args, std::istream& input, std::ostream& out) {
    print_matching(out, flow_matching(read_undirected(args, input)));
}

void run_blossom(Arguments args, std::istream& input, std::ostream& out) {
    print_matching(out, blossom(read_undirected(args, input)));
}

}  // namespace ps3::cli
