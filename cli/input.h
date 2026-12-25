#ifndef PS3_CLI_INPUT_H
#define PS3_CLI_INPUT_H

#include "commands.h"
#include "ps3/graph.h"

namespace ps3::cli {

// 仅解析普通边表的两个开关。命令可以先处理自己的参数，再传入剩余开关。
struct GraphOptions {
    Direction direction = Direction::Undirected;
    WeightMode mode = WeightMode::Unweighted;
};

GraphOptions parse_graph_options(Arguments args);
Graph read_graph(std::istream& input, GraphOptions options);

}  // namespace ps3::cli

#endif  // PS3_CLI_INPUT_H
