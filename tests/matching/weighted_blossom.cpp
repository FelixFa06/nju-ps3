#include "../../src/matching/weighted_blossom.h"
#include "test.h"

#include <algorithm>
#include <bit>
#include <cstdint>
#include <limits>
#include <random>

using namespace ps3;

namespace {

using Matrix = std::vector<std::vector<Distance>>;
using Wide = __int128_t;

// 仅供小图验算。固定集合中编号最小的点，枚举其配偶。
Wide pairing_dp(const Matrix& cost, unsigned mask, std::vector<Wide>& memo) {
    if (!mask) return 0;
    auto& best = memo[mask];
    if (best >= 0) return best;
    const int i = std::countr_zero(mask);
    mask ^= 1u << i;
    best = Wide{1} << 100;
    for (unsigned rest = mask; rest; rest &= rest - 1) {
        const int j = std::countr_zero(rest);
        best = std::min(best, cost[i][j] + pairing_dp(cost, mask ^ (1u << j), memo));
    }
    return best;
}

void verify(const Matrix& cost) {
    const auto mate = detail::minimum_weight_pairing(cost);
    CHECK(mate.size() == cost.size());
    Wide sum = 0;
    for (int i = 0; i < static_cast<int>(mate.size()); ++i) {
        const int j = mate[i];
        CHECK(i != j && mate.at(j) == i);
        if (i < j) sum += cost[i][j];
    }
    std::vector<Wide> memo(1u << cost.size(), -1);
    CHECK(sum == pairing_dp(cost, (1u << cost.size()) - 1, memo));
}

}  // namespace

TEST(weighted_blossom_against_subset_dp) {
    verify({});
    CHECK_THROWS(detail::minimum_weight_pairing({{0}}), std::invalid_argument);
    std::mt19937_64 rng(638);
    constexpr auto hi = std::numeric_limits<Distance>::max();
    for (int n = 2; n <= 14; n += 2) {
        Matrix cost(n, std::vector<Distance>(n));
        verify(cost);
        for (int trial = 0; trial < 200; ++trial) {
            for (int i = 0; i < n; ++i) {
                for (int j = 0; j < i; ++j) {
                    Distance w = rng() % 5;
                    if (trial % 3 == 1) w = hi - w;
                    if (trial % 3 == 2) w = rng() & hi;
                    cost[i][j] = cost[j][i] = w;
                }
            }
            verify(cost);
        }
    }
}
