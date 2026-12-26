#include "ai/policy_expectimax_advisor.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "ai/baseline_advisor.h"
#include "ai/board_evaluation.h"
#include "core/game.h"
#include "core/rng.h"
#include "core/rules.h"
#include "core/spawn_policy.h"

namespace ai2048::ai {
namespace {

constexpr std::array<core::Direction, 4> kDirections = {
    core::Direction::kUp,
    core::Direction::kRight,
    core::Direction::kDown,
    core::Direction::kLeft,
};

[[nodiscard]] double ReferenceAfterSpawnValue(const core::Board& board, core::RulesetId ruleset) {
  const core::SpawnWeights weights = core::ComputeSpawnWeights(board, ruleset);
  if (weights.total_weight == 0) {
    return EvaluateBoard(board);
  }
  const double p4 = static_cast<double>(weights.value_four_weight) /
                    static_cast<double>(weights.value_total_weight);
  const double total = static_cast<double>(weights.total_weight);
  double expected = 0.0;
  for (std::size_t index = 0; index < board.size(); ++index) {
    if (weights.cell_weights[index] == 0) {
      continue;
    }
    core::Board with_two = board;
    with_two[index] = 1U;
    core::Board with_four = board;
    with_four[index] = 2U;
    const double branch = (1.0 - p4) * EvaluateBoard(with_two) + p4 * EvaluateBoard(with_four);
    expected += static_cast<double>(weights.cell_weights[index]) / total * branch;
  }
  return expected;
}

[[nodiscard]] std::optional<core::Direction> ReferenceDepthOneMove(const core::Board& board,
                                                                   core::RulesetId ruleset) {
  std::optional<core::Direction> best_direction;
  double best_value = 0;
  for (const core::Direction direction : kDirections) {
    const core::MoveResult move = core::Move(board, direction);
    if (!move.moved) {
      continue;
    }
    const double value = ReferenceAfterSpawnValue(move.board, ruleset);
    if (!best_direction.has_value() || value > best_value) {
      best_value = value;
      best_direction = direction;
    }
  }
  return best_direction;
}

TEST(PolicyExpectimaxAdvisorTest, RejectsHellAndUnsupportedDepth) {
  std::string error;
  EXPECT_FALSE(PolicyExpectimaxAdvisor::Create(core::RulesetId::kHellV1, 1, &error).has_value());
  EXPECT_FALSE(error.empty());
  EXPECT_FALSE(
      PolicyExpectimaxAdvisor::Create(core::RulesetId::kHardMixV1, 0, nullptr).has_value());
  EXPECT_FALSE(
      PolicyExpectimaxAdvisor::Create(core::RulesetId::kHardMixV1, 3, nullptr).has_value());
}

TEST(PolicyExpectimaxAdvisorTest, DepthOneUsesTheActiveRulesetWeights) {
  auto hard = PolicyExpectimaxAdvisor::Create(core::RulesetId::kHardMixV1, 1, nullptr);
  auto easy = PolicyExpectimaxAdvisor::Create(core::RulesetId::kEasyV1, 1, nullptr);
  ASSERT_TRUE(hard.has_value());
  ASSERT_TRUE(easy.has_value());
  for (const auto& [advisor, ruleset] : {
           std::pair{&*hard, core::RulesetId::kHardMixV1},
           std::pair{&*easy, core::RulesetId::kEasyV1},
       }) {
    auto game = core::Game::New(ruleset, 20261226U);
    ASSERT_TRUE(game.has_value());
    for (int step = 0; step < 60; ++step) {
      const core::GameSnapshot snapshot = game->Snapshot();
      if (snapshot.game_over) {
        break;
      }
      const auto actual = advisor->Suggest(snapshot.board);
      const auto expected = ReferenceDepthOneMove(snapshot.board, ruleset);
      ASSERT_TRUE(actual.has_value());
      ASSERT_TRUE(expected.has_value());
      EXPECT_EQ(actual, expected) << "ruleset=" << static_cast<int>(ruleset) << " step=" << step;
      ASSERT_TRUE(game->ApplyMove(actual.value()).move.moved);
    }
  }
}

TEST(PolicyExpectimaxAdvisorTest, StandardPolicyMatchesFirstPartyBaseline) {
  auto policy = PolicyExpectimaxAdvisor::Create(core::RulesetId::kStdV1, 1, nullptr);
  ASSERT_TRUE(policy.has_value());
  BaselineAdvisor baseline;
  auto game = core::Game::New(core::RulesetId::kStdV1, 7U);
  ASSERT_TRUE(game.has_value());
  for (int step = 0; step < 60; ++step) {
    const core::GameSnapshot snapshot = game->Snapshot();
    if (snapshot.game_over) {
      break;
    }
    const auto policy_move = policy->Suggest(snapshot.board);
    const auto baseline_move = baseline.Suggest(snapshot.board);
    ASSERT_TRUE(policy_move.has_value());
    ASSERT_TRUE(baseline_move.has_value());
    EXPECT_EQ(policy_move, baseline_move) << "step=" << step;
    ASSERT_TRUE(game->ApplyMove(policy_move.value()).move.moved);
  }
}

TEST(PolicyExpectimaxAdvisorTest, HardPolicyFindsABoardWhereStdWeightsChooseDifferently) {
  core::Rng rng(20261226U);
  auto hard = PolicyExpectimaxAdvisor::Create(core::RulesetId::kHardMixV1, 1, nullptr);
  ASSERT_TRUE(hard.has_value());
  for (int attempt = 0; attempt < 2000; ++attempt) {
    core::Board board{};
    for (std::size_t index = 0; index < board.size(); ++index) {
      const std::uint32_t roll = rng.NextBounded(3U);
      if (roll == 0U) {
        board[index] = core::kEmptyExponent;
      } else {
        board[index] = static_cast<std::uint8_t>(1U + rng.NextBounded(7U));
      }
    }
    const auto hard_move = ReferenceDepthOneMove(board, core::RulesetId::kHardMixV1);
    const auto std_move = ReferenceDepthOneMove(board, core::RulesetId::kStdV1);
    if (hard_move.has_value() && std_move.has_value() && hard_move != std_move) {
      EXPECT_EQ(hard->Suggest(board), hard_move);
      EXPECT_NE(hard_move, std_move);
      return;
    }
  }
  FAIL() << "no distinguishing hard/std board found in 2000 attempts";
}

TEST(PolicyExpectimaxAdvisorTest, DepthTwoIsLegalAndDeterministic) {
  auto first = PolicyExpectimaxAdvisor::Create(core::RulesetId::kHardMixV1, 2, nullptr);
  auto second = PolicyExpectimaxAdvisor::Create(core::RulesetId::kHardMixV1, 2, nullptr);
  ASSERT_TRUE(first.has_value());
  ASSERT_TRUE(second.has_value());
  auto game = core::Game::New(core::RulesetId::kHardMixV1, 999U);
  ASSERT_TRUE(game.has_value());
  const core::GameSnapshot snapshot = game->Snapshot();
  const auto a = first->Suggest(snapshot.board);
  const auto b = second->Suggest(snapshot.board);
  ASSERT_TRUE(a.has_value());
  EXPECT_EQ(a, b);
  EXPECT_TRUE(core::Move(snapshot.board, a.value()).moved);
}

}  // namespace
}  // namespace ai2048::ai
