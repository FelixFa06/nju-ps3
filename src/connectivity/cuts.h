#ifndef PS3_CONNECTIVITY_CUTS_H
#define PS3_CONNECTIVITY_CUTS_H

#include <vector>

#include "ps3/connectivity.h"

namespace ps3::detail {

// 空掩码表示保留所有边。弗勒里算法用此接口跳过已走过的边。
CutResult find_cuts(const Graph& g, const std::vector<bool>& removed);

}  // namespace ps3::detail

#endif  // PS3_CONNECTIVITY_CUTS_H
