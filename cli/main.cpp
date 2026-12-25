#include "commands.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace ps3::cli {

namespace {

constexpr std::string_view graph_flags = "[--directed] [--weighted]";
constexpr Command commands[] = {
    {"degrees", graph_flags, "逐行输出顶点编号、总度，有向图再输出出度、入度", degrees},
    {"has-self-loop", graph_flags, "判定是否存在自环", check_self_loop},
    {"has-parallel-edges", graph_flags, "判定是否存在重边，有向图区分方向", check_parallel_edges},
    {"is-simple", graph_flags, "判定是否既无自环又无重边", check_simple},
};

void dispatch(Arguments args, std::istream& input, std::ostream& output) {
    if (args.empty()) {
        throw std::invalid_argument("缺少命令，使用 --help 查看用法");
    }
    const auto name = args.front();
    args = args.subspan(1);
    if (name == "--list" && args.empty()) {
        for (const auto& command : commands) {
            output << command.name << '\n';
        }
        return;
    }
    if (name == "--help" && args.empty()) {
        output << "用法  ./run.sh <命令> [参数] < 输入文件\n"
                  "      ./run.sh --list | --help | <命令> --help\n";
        for (const auto& command : commands) {
            output << "  " << command.name << "  " << command.description << '\n';
        }
        return;
    }
    for (const auto& command : commands) {
        if (name == command.name) {
            if (args.size() == 1 && args.front() == "--help") {
                output << "用法  ./run.sh " << name << ' ' << command.usage << '\n'
                       << command.description << '\n'
                       << "标准输入首行 n m，随后 m 行 u v，赋权图每行追加整数权值 w。\n"
                          "顶点从 0 编号。--directed 指定有向图，--weighted 指定赋权图。\n";
            } else {
                command.run(args, input, output);
            }
            return;
        }
    }
    throw std::invalid_argument("未知命令或用法错误 " + std::string(name));
}

}  // namespace
}  // namespace ps3::cli

int main(int argc, char* argv[]) {
    try {
        std::ios::sync_with_stdio(false);
        std::cin.tie(nullptr);
        const std::vector<std::string_view> args(argv + 1, argv + argc);
        // 在命令成功结束后统一写出，避免输入或计算错误留下部分解。
        std::ostringstream result;
        result.exceptions(std::ios::badbit | std::ios::failbit);
        ps3::cli::dispatch(args, std::cin, result);
        std::cout << result.view() << std::flush;
        if (!std::cout) {
            throw std::runtime_error("写入结果失败");
        }
        return 0;
    } catch (const std::invalid_argument& e) {
        std::cerr << "输入错误  " << e.what() << '\n';
        return 1;
    } catch (const std::out_of_range& e) {
        std::cerr << "编号错误  " << e.what() << '\n';
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "执行错误  " << e.what() << '\n';
        return 2;
    }
}
