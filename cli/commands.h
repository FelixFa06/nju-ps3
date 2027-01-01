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
    std::string_view example;
};

Handler degrees;
Handler check_self_loop;
Handler check_parallel_edges;
Handler check_simple;

Handler check_connected;
Handler check_pair;
Handler components;
Handler cut_vertices;
Handler cut_edges;
Handler blocks;
Handler run_scc;
Handler check_strongly_connected;
Handler run_strong_orientation;

Handler run_dfs;
Handler run_bfs;
Handler bfs_path;
Handler check_tree;
Handler check_forest;
Handler check_bipartite;
Handler bipartition;
Handler check_euler_trail;
Handler check_euler_circuit;
Handler run_fleury;
Handler run_hierholzer;
Handler run_edmonds_johnson;

Handler run_prim;
Handler run_kruskal;

Handler run_hungarian;
Handler run_hopcroft_karp;
Handler run_blossom;
Handler run_flow_matching;

Handler run_ford_fulkerson;
Handler run_edmonds_karp;
Handler run_dinic;
Handler run_min_cut;
Handler run_edge_connectivity;
Handler run_vertex_connectivity;

Handler run_edge_independent;
Handler run_edge_cover;
Handler run_edge_dominate;
Handler run_vertex_independent;
Handler run_vertex_cover;
Handler run_vertex_dominate;

Handler run_dcec;
Handler run_misra_gries;
Handler run_vertex_coloring;
Handler check_planar;

Handler run_bellman_ford;
Handler run_dag_sssp;
Handler run_dijkstra;
Handler run_floyd_warshall;
Handler run_johnson;

}  // namespace ps3::cli

#endif  // PS3_CLI_COMMANDS_H
