#ifndef PS3_CLI_INPUT_H
#define PS3_CLI_INPUT_H

#include "commands.h"
#include "ps3/graph.h"

namespace ps3::cli {

// 普通边表的方向和赋权开关。
struct GraphOptions {
    Direction direction = Direction::Undirected;
    WeightMode mode = WeightMode::Unweighted;
};

VertexId parse_vertex(std::string_view token);
// 提供 source 或 target 指针时，对应的 --source 或 --target 必须恰好出现一次。
GraphOptions parse_graph_options(Arguments args, VertexId* source = nullptr,
                                 VertexId* target = nullptr);
Graph read_graph(std::istream& input, GraphOptions options);

}  // namespace ps3::cli

#endif  // PS3_CLI_INPUT_H
