#ifndef AI2048_CORE_SPAWN_POLICY_H_
#define AI2048_CORE_SPAWN_POLICY_H_

#include <array>
#include <cstdint>
#include <optional>

#include "core/board.h"
#include "core/rng.h"
#include "core/ruleset.h"

namespace ai2048::core {

inline constexpr std::uint32_t kValueWeightTotal = 100;

// Exact integer distribution for one stochastic spawn. For a cell c:
//   P(c) = cell_weights[c] / total_weight (non-empty cells have weight 0)
//   P(value=4) = value_four_weight / value_total_weight, independent of c.
// For hard-mix-v1 the common denominator is 100 * |A| * S * n (see spawn_policy.cpp).
struct SpawnWeights {
  std::array<std::uint64_t, kCellCount> cell_weights{};
  std::uint64_t total_weight = 0;
  std::uint32_t value_four_weight = 0;
  std::uint32_t value_total_weight = kValueWeightTotal;
};

struct SpawnOutcome {
  int cell = -1;
  std::uint8_t exponent = kEmptyExponent;
};

// Stochastic rulesets only (std-v1, easy-v1, hard-mix-v1). hell-v1 returns zero weights.
[[nodiscard]] SpawnWeights ComputeSpawnWeights(const Board& board, RulesetId ruleset) noexcept;

// Draw order is fixed: value roll on [0, value_total_weight), then cell roll on [0, total_weight).
// Advancing Rng happens only here; invalid moves must call neither this nor the roll functions.
[[nodiscard]] std::optional<SpawnOutcome> SampleSpawn(const Board& board, RulesetId ruleset,
                                                      Rng& rng) noexcept;

}  // namespace ai2048::core

#endif  // AI2048_CORE_SPAWN_POLICY_H_
