#ifndef PS3_CLI_COMMANDS_H
#define PS3_CLI_COMMANDS_H

#include <iosfwd>
#include <span>
#include <string_view>

namespace ps3::cli {

using Arguments = std::span<const std::string_view>;
using Handler = void(Arguments, std::istream&, std::ostream&);

struct Command {
    std::string_view name;
    std::string_view usage;
    std::string_view description;
    Handler* run;
};

Handler degrees;
Handler check_self_loop;
Handler check_parallel_edges;
Handler check_simple;

}  // namespace ps3::cli

#endif  // PS3_CLI_COMMANDS_H
