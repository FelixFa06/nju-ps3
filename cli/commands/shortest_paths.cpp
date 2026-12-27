#include "input.h"
#include "ps3/shortest_paths.h"

#include <ostream>

namespace ps3::cli {
namespace {

void print_distance(std::ostream& out, std::optional<Distance> d) {
    if (d) out << *d;
    else out << "INF";
}

void print_source(std::ostream& out, const std::optional<ShortestPaths>& result) {
    if (!result) {
        out << "NEGATIVE_CYCLE\n";
        return;
    }
    for (std::size_t v = 0; v < result->distance.size(); ++v) {
        out << v << ' ';
        print_distance(out, result->distance[v]);
        out << '\n';
    }
}

void print_matrix(std::ostream& out, const std::optional<AllPairsShortestPaths>& result) {
    if (!result) {
        out << "NEGATIVE_CYCLE\n";
        return;
    }
    for (const auto& row : *result) {
        for (std::size_t v = 0; v < row.distance.size(); ++v) {
            if (v) out << ' ';
            print_distance(out, row.distance[v]);
        }
        out << '\n';
    }
}

}  // namespace

void run_bellman_ford(Arguments args, std::istream& input, std::ostream& out) {
    VertexId source;
    const auto g = read_graph(input, parse_graph_options(args, &source));
    print_source(out, bellman_ford(g, source));
}

void run_dag_shortest_paths(Arguments args, std::istream& input, std::ostream& out) {
    VertexId source;
    const auto g = read_graph(input, parse_graph_options(args, &source));
    print_source(out, dag_shortest_paths(g, source));
}

void run_dijkstra(Arguments args, std::istream& input, std::ostream& out) {
    VertexId source;
    const auto g = read_graph(input, parse_graph_options(args, &source));
    print_source(out, dijkstra(g, source));
}

void run_floyd_warshall(Arguments args, std::istream& input, std::ostream& out) {
    print_matrix(out, floyd_warshall(read_graph(input, parse_graph_options(args))));
}

void run_johnson(Arguments args, std::istream& input, std::ostream& out) {
    print_matrix(out, johnson(read_graph(input, parse_graph_options(args))));
}

}  // namespace ps3::cli
