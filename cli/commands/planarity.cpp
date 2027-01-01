#include "undirected.h"
#include "ps3/planarity.h"

#include <ostream>

namespace ps3::cli {

void check_planar(Arguments args, std::istream& input, std::ostream& out) {
    out << (is_planar(read_undirected(args, input)) ? "YES\n" : "NO\n");
}

}  // namespace ps3::cli
