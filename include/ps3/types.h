#ifndef PS3_TYPES_H
#define PS3_TYPES_H

namespace ps3 {

// 顶点和边都从 0 开始编号，-1 表示没有对应的顶点或边。
using VertexId = int;
using EdgeId = int;
inline constexpr VertexId INVALID_VERTEX = -1;
inline constexpr EdgeId INVALID_EDGE = -1;

using Weight = long long;
using Distance = long long;
using Capacity = long long;
using Cost = long long;

enum class Direction { Undirected, Directed };
enum class WeightMode { Unweighted, Weighted };

struct Edge {
    VertexId u, v;  // 有向图中表示弧 u → v。
    Weight weight;  // 无权图中恒为 1。
};

struct AdjEntry {
    VertexId to;  // 邻点。在有向图的出表中为弧头，入表中为弧尾。
    EdgeId id;    // 通过 Graph::edge(id) 取得原边及其权值。
};

}  // namespace ps3

#endif  // PS3_TYPES_H
