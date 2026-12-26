#ifndef PS3_CONNECTIVITY_H
#define PS3_CONNECTIVITY_H

#include "ps3/graph.h"

namespace ps3 {

// 仅用于无向图，忽略权值。以下连通性查询和 DFSCV 允许自环和重边。
bool is_connected(const Graph& g);
bool connected(const Graph& g, VertexId u, VertexId v);

// 按 DFS 森林的选根顺序和访问顺序分组。
std::vector<std::vector<VertexId>> components(const Graph& g);

struct CutResult {
    std::vector<VertexId> cut_vertices;
    std::vector<EdgeId> cut_edges;  // 原图边号，按 DFS 回溯时发现的顺序。
};

CutResult dfscv(const Graph& g);

struct Block {
    std::vector<VertexId> vertices;
    std::vector<EdgeId> edges;  // 原图边号。孤立点自成一块，边集为空。
};

// 求所有极大的无割点连通子图。允许重边，含自环时抛出 std::invalid_argument。
std::vector<Block> dfsblk(const Graph& g);

}  // namespace ps3

#endif  // PS3_CONNECTIVITY_H
