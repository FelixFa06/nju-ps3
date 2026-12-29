#ifndef PS3_CLI_UNDIRECTED_H
#define PS3_CLI_UNDIRECTED_H

#include "input.h"

namespace ps3::cli {

enum class Parameters { None, Source, Pair, Euler, Dominate };

struct Options {
    GraphOptions graph;
    VertexId source = INVALID_VERTEX;
    VertexId target = INVALID_VERTEX;
    bool circuit = false;
    bool textbook = false;
};

Options parse(Arguments args, Parameters params);
Graph read_undirected(Arguments args, std::istream& input);
void print_sequence(std::ostream& out, std::span<const int> ids);

}  // namespace ps3::cli

#endif  // PS3_CLI_UNDIRECTED_H
