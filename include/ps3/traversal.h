#ifndef PS3_TRAVERSAL_H
#define PS3_TRAVERSAL_H

#include <optional>
#include <vector>

#include "ps3/connectivity.h"  // 兼容原先只包含 traversal.h 的调用者。
#include "ps3/graph.h"

namespace ps3 {

// 本模块仅用于无向图。BFS 要求无权，邮递路线使用权值，其余忽略权值。
struct DFSResult {
    std::vector<VertexId> order;
    std::vector<VertexId> parent;  // 根和未访问顶点为 INVALID_VERTEX。
    std::vector<int> component;   // 分支从 0 编号，未访问顶点为 -1。
    int component_count = 0;
};

DFSResult dfs(const Graph& g, VertexId source);  // 只访问起点所在分支。
DFSResult dfs(const Graph& g);                   // 按编号依次选根，遍历全图。

struct BFSResult {
    std::vector<VertexId> order;
    std::vector<std::optional<Distance>> distance;
    std::vector<VertexId> parent;
    std::vector<EdgeId> parent_edge;

    // 不可达返回 nullopt，编号越界抛出 out_of_range。
    std::optional<std::vector<VertexId>> path_to(VertexId target) const;
};

BFSResult bfs(const Graph& g, VertexId source);

bool is_tree(const Graph& g);
bool is_forest(const Graph& g);
// 按顶点编号返回所属部分（0 或 1），非二分图返回 nullopt。
std::optional<std::vector<int>> dfsbpt(const Graph& g);
bool is_bipartite(const Graph& g);

struct Trail {
    std::vector<VertexId> vertices;
    std::vector<EdgeId> edges;  // edges[i] 连接 vertices[i] 和 vertices[i+1]。
};

// 欧拉迹包含欧拉回路。零图没有起点，有顶点但无边时返回只含顶点 0 的回路。
bool has_euler_trail(const Graph& g);
bool has_euler_circuit(const Graph& g);
std::optional<Trail> fleury(const Graph& g, bool require_circuit = false);
std::optional<Trail> hierholzer(const Graph& g, bool require_circuit = false);

struct PostmanResult {
    Cost cost;
    std::vector<VertexId> vertices;
    std::vector<EdgeId> edges;  // 按经过顺序列出原边号，允许重复。
};

// 非负权无向图的最优闭邮递路线。非孤立部分不连通或零图时返回 nullopt。
std::optional<PostmanResult> edmonds_johnson(const Graph& g);

}  // namespace ps3

#endif  // PS3_TRAVERSAL_H
