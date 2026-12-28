#ifndef PS3_MATCHING_WEIGHTED_BLOSSOM_H
#define PS3_MATCHING_WEIGHTED_BLOSSOM_H

#include <vector>

#include "ps3/types.h"

namespace ps3::detail {

// 邮递员问题的辅助图。输入偶数阶、对称、非负的完全图距离矩阵，返回配偶数组。
std::vector<int> minimum_weight_pairing(const std::vector<std::vector<Distance>>& cost);

}  // namespace ps3::detail

#endif  // PS3_MATCHING_WEIGHTED_BLOSSOM_H
