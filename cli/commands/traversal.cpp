#include "undirected.h"
#include "ps3/traversal.h"

#include <ostream>

namespace ps3::cli {
namespace {

void print_trail(std::ostream& out, const std::optional<Trail>& trail) {
    if (!trail) {
        out << "NO_SOLUTION\n";
        return;
    }
    print_sequence(out, trail->vertices);
    print_sequence(out, trail->edges);
}

}  // namespace

void run_dfs(Arguments args, std::istream& input, std::ostream& out) {
    const auto options = parse(args, Parameters::Source);
    print_sequence(out, dfs(read_graph(input, options.graph), options.source).order);
}

void run_bfs(Arguments args, std::istream& input, std::ostream& out) {
    const auto options = parse(args, Parameters::Source);
    const auto g = read_graph(input, options.graph);
    const auto result = bfs(g, options.source);
    for (VertexId u = 0; u < g.vertex_count(); ++u) {
        out << u << ' ';
        if (result.distance[u]) out << *result.distance[u];
        else out << "INF";
        out << '\n';
    }
}

void shortest_path(Arguments args, std::istream& input, std::ostream& out) {
    const auto options = parse(args, Parameters::Pair);
    const auto g = read_graph(input, options.graph);
    const auto path = bfs(g, options.source).path_to(options.target);
    if (path) print_sequence(out, *path);
    else out << "INF\n";
}

void check_tree(Arguments args, std::istream& input, std::ostream& out) {
    out << (is_tree(read_undirected(args, input)) ? "YES\n" : "NO\n");
}

void check_forest(Arguments args, std::istream& input, std::ostream& out) {
    out << (is_forest(read_undirected(args, input)) ? "YES\n" : "NO\n");
}

void check_bipartite(Arguments args, std::istream& input, std::ostream& out) {
    out << (is_bipartite(read_undirected(args, input)) ? "YES\n" : "NO\n");
}

void bipartition(Arguments args, std::istream& input, std::ostream& out) {
    const auto g = read_undirected(args, input);
    const auto part = dfsbpt(g);
    if (!part) {
        out << "NO_SOLUTION\n";
        return;
    }
    std::vector<VertexId> sides[2];
    for (VertexId u = 0; u < g.vertex_count(); ++u) sides[(*part)[u]].push_back(u);
    print_sequence(out, sides[0]);
    print_sequence(out, sides[1]);
}

void check_euler_trail(Arguments args, std::istream& input, std::ostream& out) {
    out << (has_euler_trail(read_undirected(args, input)) ? "YES\n" : "NO\n");
}

void check_euler_circuit(Arguments args, std::istream& input, std::ostream& out) {
    out << (has_euler_circuit(read_undirected(args, input)) ? "YES\n" : "NO\n");
}

void run_fleury(Arguments args, std::istream& input, std::ostream& out) {
    const auto options = parse(args, Parameters::Euler);
    print_trail(out, fleury(read_graph(input, options.graph), options.circuit));
}

void run_hierholzer(Arguments args, std::istream& input, std::ostream& out) {
    const auto options = parse(args, Parameters::Euler);
    print_trail(out, hierholzer(read_graph(input, options.graph), options.circuit));
}

void run_edmonds_johnson(Arguments args, std::istream& input, std::ostream& out) {
    const auto result = edmonds_johnson(read_undirected(args, input));
    if (!result) {
        out << "NO_SOLUTION\n";
        return;
    }
    out << result->cost << '\n';
    print_sequence(out, result->vertices);
    print_sequence(out, result->edges);
}

}  // namespace ps3::cli
