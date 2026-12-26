#include "core/spawn_policy.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <numeric>
#include <utility>

#include "core/board.h"
#include "core/rng.h"
#include "core/ruleset.h"

namespace ai2048::core {
namespace {

[[nodiscard]] std::size_t TestCellIndex(int row, int col) {
  return static_cast<std::size_t>(row) * static_cast<std::size_t>(kBoardSize) +
         static_cast<std::size_t>(col);
}

[[nodiscard]] SpawnWeights ExpectedHardWeights(const Board& board,
                                               const std::array<bool, kCellCount>& is_adjacent) {
  SpawnWeights expected;
  expected.value_four_weight = 20;
  int empty_count = 0;
  int adjacency_count = 0;
  std::array<std::uint64_t, kCellCount> pressure{};
  for (std::size_t index = 0; index < board.size(); ++index) {
    if (is_adjacent[index]) {
      ++adjacency_count;
    }
    if (board[index] != kEmptyExponent) {
      continue;
    }
    ++empty_count;
    const auto row = static_cast<int>(index) / kBoardSize;
    const auto col = static_cast<int>(index) % kBoardSize;
    int row_occupied = 0;
    int col_occupied = 0;
    for (int offset = 0; offset < kBoardSize; ++offset) {
      if (board[TestCellIndex(row, offset)] != kEmptyExponent) {
        ++row_occupied;
      }
      if (board[TestCellIndex(offset, col)] != kEmptyExponent) {
        ++col_occupied;
      }
    }
    const int pressure_level = std::max(row_occupied, col_occupied);
    pressure[index] = std::uint64_t{1} << pressure_level;
  }

  const std::uint64_t n = static_cast<std::uint64_t>(empty_count);
  const std::uint64_t k = static_cast<std::uint64_t>(adjacency_count);
  std::uint64_t pressure_sum = 0;
  for (const std::uint64_t weight : pressure) {
    pressure_sum += weight;
  }
  expected.total_weight = 100ULL * k * pressure_sum * n;
  for (std::size_t index = 0; index < board.size(); ++index) {
    if (board[index] != kEmptyExponent) {
      continue;
    }
    const std::uint64_t a_fraction = is_adjacent[index] ? 1ULL : 0ULL;
    expected.cell_weights[index] = 45ULL * a_fraction * pressure_sum * n +
                                   30ULL * k * pressure[index] * n + 25ULL * k * pressure_sum;
  }
  return expected;
}

[[nodiscard]] std::uint64_t SumWeights(const SpawnWeights& weights) {
  return std::accumulate(weights.cell_weights.begin(), weights.cell_weights.end(), 0ULL);
}

}  // namespace

TEST(RulesetTest, NamesAndParsingRoundTrip) {
  EXPECT_EQ(RulesetName(RulesetId::kStdV1), "std-v1");
  EXPECT_EQ(RulesetName(RulesetId::kEasyV1), "easy-v1");
  EXPECT_EQ(RulesetName(RulesetId::kHardMixV1), "hard-mix-v1");
  EXPECT_EQ(RulesetName(RulesetId::kHellV1), "hell-v1");
  for (const RulesetId ruleset : kAllRulesets) {
    const auto parsed = ParseRuleset(RulesetName(ruleset));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed.value(), ruleset);
  }
  EXPECT_FALSE(ParseRuleset("unknown").has_value());
  EXPECT_TRUE(IsStochasticRuleset(RulesetId::kStdV1));
  EXPECT_TRUE(IsStochasticRuleset(RulesetId::kEasyV1));
  EXPECT_TRUE(IsStochasticRuleset(RulesetId::kHardMixV1));
  EXPECT_FALSE(IsStochasticRuleset(RulesetId::kHellV1));
}

TEST(SpawnPolicyTest, UniformRulesetsUseExpectedValueProbabilities) {
  Board board{};
  board[0] = 6;
  board[5] = 4;
  for (const auto& [ruleset, expected_four_weight] :
       {std::pair{RulesetId::kStdV1, 10}, std::pair{RulesetId::kEasyV1, 5}}) {
    const SpawnWeights weights = ComputeSpawnWeights(board, ruleset);
    EXPECT_EQ(weights.value_total_weight, 100U);
    EXPECT_EQ(weights.value_four_weight, expected_four_weight);
    EXPECT_EQ(weights.total_weight, 14U);
    EXPECT_EQ(SumWeights(weights), 14U);
    for (std::size_t index = 0; index < board.size(); ++index) {
      EXPECT_EQ(weights.cell_weights[index], board[index] == 0 ? 1U : 0U);
    }
  }
  EXPECT_EQ(ComputeSpawnWeights(board, RulesetId::kHellV1).total_weight, 0U);
}

TEST(SpawnPolicyTest, HardWeightsMatchHandComputedFormulaForAdjacency) {
  Board board{};
  board[0] = 6;  // 64 at (0,0)
  board[5] = 4;  // 16 at (1,1)
  std::array<bool, kCellCount> adjacency{};
  adjacency[1] = true;  // (0,1)
  adjacency[4] = true;  // (1,0)
  const SpawnWeights expected = ExpectedHardWeights(board, adjacency);
  const SpawnWeights actual = ComputeSpawnWeights(board, RulesetId::kHardMixV1);
  EXPECT_EQ(actual.value_four_weight, 20U);
  EXPECT_EQ(actual.total_weight, 67200U);
  EXPECT_EQ(SumWeights(actual), actual.total_weight);
  EXPECT_EQ(actual.cell_weights, expected.cell_weights);
  EXPECT_EQ(actual.cell_weights[1], 18000U);
  EXPECT_EQ(actual.cell_weights[4], 18000U);
  EXPECT_EQ(actual.cell_weights[2], 2880U);
  EXPECT_EQ(actual.cell_weights[10], 2040U);
  EXPECT_EQ(actual.cell_weights[5], 0U);
}

TEST(SpawnPolicyTest, HardAdjacencyFallsBackToNextHighestAttachableTile) {
  Board board{};
  board[0] = 4;   // 16 at (0,0); both neighbours occupied => not attachable
  board[1] = 1;   // 2 blocks (0,1)
  board[4] = 2;   // 4 blocks (1,0)
  board[10] = 3;  // 8 at (2,2); all four neighbours empty
  std::array<bool, kCellCount> adjacency{};
  adjacency[6] = true;   // (1,2)
  adjacency[9] = true;   // (2,1)
  adjacency[11] = true;  // (2,3)
  adjacency[14] = true;  // (3,2)
  const SpawnWeights expected = ExpectedHardWeights(board, adjacency);
  const SpawnWeights actual = ComputeSpawnWeights(board, RulesetId::kHardMixV1);
  EXPECT_EQ(actual.cell_weights, expected.cell_weights);
  EXPECT_EQ(actual.total_weight, expected.total_weight);
}

TEST(SpawnPolicyTest, HardAdjacencyUnionsEqualHighestTiles) {
  Board board{};
  board[0] = 4;   // 16 at (0,0)
  board[10] = 4;  // another 16 at (2,2)
  std::array<bool, kCellCount> adjacency{};
  adjacency[1] = true;   // (0,1)
  adjacency[4] = true;   // (1,0)
  adjacency[6] = true;   // (1,2)
  adjacency[9] = true;   // (2,1)
  adjacency[11] = true;  // (2,3)
  adjacency[14] = true;  // (3,2)
  const SpawnWeights expected = ExpectedHardWeights(board, adjacency);
  const SpawnWeights actual = ComputeSpawnWeights(board, RulesetId::kHardMixV1);
  EXPECT_EQ(actual.cell_weights, expected.cell_weights);
  EXPECT_EQ(actual.total_weight, expected.total_weight);
}

TEST(SpawnPolicyTest, HardOnEmptyBoardFallsBackToUniformPositions) {
  const Board board{};
  const SpawnWeights actual = ComputeSpawnWeights(board, RulesetId::kHardMixV1);
  EXPECT_EQ(actual.total_weight, 409600U);
  EXPECT_EQ(actual.value_four_weight, 20U);
  EXPECT_EQ(SumWeights(actual), actual.total_weight);
  for (const std::uint64_t weight : actual.cell_weights) {
    EXPECT_EQ(weight, 25600U);
  }
}

TEST(SpawnPolicyTest, SampleSpawnIsReproducibleAndFollowsStandardDimensions) {
  constexpr int kTrials = 20000;
  constexpr Board kEmptyBoard{};
  Rng first(20261226);
  Rng second(20261226);
  int fours = 0;
  for (int trial = 0; trial < kTrials; ++trial) {
    const auto a = SampleSpawn(kEmptyBoard, RulesetId::kStdV1, first);
    const auto b = SampleSpawn(kEmptyBoard, RulesetId::kStdV1, second);
    ASSERT_TRUE(a.has_value());
    ASSERT_TRUE(b.has_value());
    EXPECT_EQ(a->cell, b->cell);
    EXPECT_EQ(a->exponent, b->exponent);
    EXPECT_GE(a->cell, 0);
    EXPECT_LT(a->cell, kCellCount);
    EXPECT_TRUE(a->exponent == 1U || a->exponent == 2U);
    if (a->exponent == 2U) {
      ++fours;
    }
  }
  EXPECT_NEAR(static_cast<double>(fours) / kTrials, 0.10, 0.015);
}

TEST(SpawnPolicyTest, HardSamplingPrefersAdjacencyTargetsAndHonoursP4) {
  constexpr int kTrials = 30000;
  Board board{};
  board[0] = 6;
  board[5] = 4;
  Rng rng(77);
  int adjacency_hits = 0;
  int fours = 0;
  for (int trial = 0; trial < kTrials; ++trial) {
    const auto spawn = SampleSpawn(board, RulesetId::kHardMixV1, rng);
    ASSERT_TRUE(spawn.has_value());
    EXPECT_NE(spawn->cell, 0);
    EXPECT_NE(spawn->cell, 5);
    if (spawn->cell == 1 || spawn->cell == 4) {
      ++adjacency_hits;
    }
    if (spawn->exponent == 2U) {
      ++fours;
    }
  }
  EXPECT_NEAR(static_cast<double>(adjacency_hits) / kTrials, 36000.0 / 67200.0, 0.02);
  EXPECT_NEAR(static_cast<double>(fours) / kTrials, 0.20, 0.02);
}

}  // namespace ai2048::core
