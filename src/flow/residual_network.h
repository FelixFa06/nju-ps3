#ifndef PS3_RESIDUAL_NETWORK_H
#define PS3_RESIDUAL_NETWORK_H

#include "ps3/flow.h"

namespace ps3::detail {

// 原弧 i 对应 2i 和 2i+1，两条剩余弧的容量和始终为原容量。
struct ResidualNetwork {
    struct Arc {
        VertexId to;
        Capacity cap;
    };

    int s, t;
    Capacity value = 0;
    std::vector<Arc> arcs;
    std::vector<std::vector<std::size_t>> adj;

    explicit ResidualNetwork(const FlowNetwork& network);
    bool bfs(std::vector<int>& level, std::vector<std::size_t>* parent = nullptr) const;
    void augment(const std::vector<std::size_t>& parent);
    MaxFlowResult result(const std::vector<int>& level) const;
};

}  // namespace ps3::detail

#endif  // PS3_RESIDUAL_NETWORK_H
