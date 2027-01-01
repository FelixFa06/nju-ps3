#include "input.h"

#include <charconv>
#include <istream>
#include <stdexcept>
#include <string>

namespace ps3::cli {

VertexId parse_vertex(std::string_view token) {
    VertexId id;
    const auto end = token.data() + token.size();
    const auto result = std::from_chars(token.data(), end, id);
    if (result.ec != std::errc{} || result.ptr != end || id < 0) {
        throw std::invalid_argument("顶点编号必须为非负整数");
    }
    return id;
}

GraphOptions parse_graph_options(Arguments args, VertexId* source, VertexId* target) {
    GraphOptions options;
    if (source) *source = INVALID_VERTEX;
    if (target) *target = INVALID_VERTEX;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const auto arg = args[i];
        if (arg == "--directed" && options.direction == Direction::Undirected) {
            options.direction = Direction::Directed;
        } else if (arg == "--weighted" && options.mode == WeightMode::Unweighted) {
            options.mode = WeightMode::Weighted;
        } else if (arg == "--source" && source && *source == INVALID_VERTEX && i + 1 < args.size()) {
            *source = parse_vertex(args[++i]);
        } else if (arg == "--target" && target && *target == INVALID_VERTEX && i + 1 < args.size()) {
            *target = parse_vertex(args[++i]);
        } else {
            throw std::invalid_argument("未知或重复的参数 " + std::string(arg));
        }
    }
    if (source && *source == INVALID_VERTEX) throw std::invalid_argument("缺少 --source");
    if (target && *target == INVALID_VERTEX) throw std::invalid_argument("缺少 --target");
    return options;
}

namespace {

constexpr std::string_view whitespace = " \t\r\v\f";

class InputRow {
public:
    InputRow(std::istream& input, long long number) : number_(number) {
        if (!std::getline(input, line_)) {
            if (input.bad()) {
                throw std::runtime_error("读取输入失败");
            }
            fail("缺少数据行");
        }
        rest_ = line_;
    }

    template<class T>
    T integer() {
        const auto start = rest_.find_first_not_of(whitespace);
        if (start == std::string_view::npos) {
            fail("缺少整数");
        }
        rest_.remove_prefix(start);
        const auto token = rest_.substr(0, rest_.find_first_of(whitespace));
        rest_.remove_prefix(token.size());

        const char* begin = token.data();
        const char* end = begin + token.size();
        if (*begin == '+') {
            ++begin;
            if (begin == end || *begin == '-') {
                fail("整数格式错误");
            }
        }
        T value;
        const auto result = std::from_chars(begin, end, value);
        if (result.ec != std::errc{} || result.ptr != end) {
            fail("整数格式错误或超出范围");
        }
        return value;
    }

    void finish() const {
        if (rest_.find_first_not_of(whitespace) != std::string_view::npos) {
            fail("多余的字段");
        }
    }

    [[noreturn]] void fail(const char* reason) const {
        throw std::invalid_argument("第 " + std::to_string(number_) + " 行 " + reason);
    }

private:
    long long number_;
    std::string line_;
    std::string_view rest_;
};

}  // namespace

Graph read_graph(std::istream& input, GraphOptions options) {
    InputRow header(input, 1);
    const int n = header.integer<int>();
    const int m = header.integer<int>();
    header.finish();
    if (n < 0 || m < 0) {
        header.fail("顶点数和边数必须非负");
    }

    Graph graph(n, options.direction, options.mode);
    for (int i = 0; i < m; ++i) {
        InputRow row(input, 2LL + i);
        const auto u = row.integer<VertexId>();
        const auto v = row.integer<VertexId>();
        if (u < 0 || u >= n || v < 0 || v >= n) {
            row.fail("顶点编号越界");
        }
        if (graph.is_weighted()) {
            const auto w = row.integer<Weight>();
            row.finish();
            graph.add_edge(u, v, w);
        } else {
            row.finish();
            graph.add_edge(u, v);
        }
    }
    input >> std::ws;
    if (input.bad()) {
        throw std::runtime_error("读取输入失败");
    }
    if (!input.eof()) {
        throw std::invalid_argument("边表后存在多余数据");
    }
    return graph;
}

}  // namespace ps3::cli
