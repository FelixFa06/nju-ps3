#include "undirected.h"

#include <charconv>
#include <ostream>
#include <stdexcept>
#include <string>

namespace ps3::cli {

Options parse(Arguments args, Parameters params) {
    Options options;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const auto flag = args[i];
        if (flag == "--weighted" && options.graph.mode == WeightMode::Unweighted) {
            options.graph.mode = WeightMode::Weighted;
        } else if (flag == "--circuit" && params == Parameters::Euler && !options.circuit) {
            options.circuit = true;
        } else if ((flag == "--source" && (params == Parameters::Source || params == Parameters::Pair))
                   || (flag == "--target" && params == Parameters::Pair)) {
            auto& id = flag == "--source" ? options.source : options.target;
            if (id != INVALID_VERTEX || ++i == args.size()) {
                throw std::invalid_argument("重复参数或缺少编号 " + std::string(flag));
            }
            const auto token = args[i];
            const auto end = token.data() + token.size();
            const auto result = std::from_chars(token.data(), end, id);
            if (result.ec != std::errc{} || result.ptr != end || id < 0) {
                throw std::invalid_argument("顶点编号必须为非负整数");
            }
        } else {
            throw std::invalid_argument("不支持或重复的参数 " + std::string(flag));
        }
    }
    if ((params == Parameters::Source || params == Parameters::Pair) && options.source < 0) {
        throw std::invalid_argument("缺少 --source");
    }
    if (params == Parameters::Pair && options.target < 0) {
        throw std::invalid_argument("缺少 --target");
    }
    return options;
}

Graph read_undirected(Arguments args, std::istream& input) {
    return read_graph(input, parse(args, Parameters::None).graph);
}

void print_sequence(std::ostream& out, std::span<const int> ids) {
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (i) out << ' ';
        out << ids[i];
    }
    out << '\n';
}

}  // namespace ps3::cli
