#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>

#include "ai/adversarial_advisor.h"
#include "ai/adversarial_spawner.h"
#include "ai/board_evaluation.h"
#include "ai/greedy_advisor.h"
#include "core/game.h"
#include "core/rng.h"
#include "core/rules.h"

namespace ai2048::ai {
namespace {

constexpr double kTerminalValue = -1.0e30;
constexpr std::array<core::Direction, 4> kDirections = {
    core::Direction::kUp,
    core::Direction::kRight,
    core::Direction::kDown,
    core::Direction::kLeft,
};

[[nodiscard]] std::optional<core::Direction> FirstLegalDirection(const core::Board& board) {
  for (const core::Direction direction : kDirections) {
    if (core::Move(board, direction).moved) {
      return direction;
    }
  }
  return std::nullopt;
}

[[nodiscard]] double ReferenceBestImmediateReplyValue(const core::Board& board) {
  double best = kTerminalValue;
  for (const core::Direction direction : kDirections) {
    const core::MoveResult move = core::Move(board, direction);
    if (move.moved) {
      best = std::max(best, EvaluateBoard(move.board));
    }
  }
  return best;
}

[[nodiscard]] std::optional<core::SpawnOutcome> ReferenceSpawn(const core::Board& board) {
  std::optional<core::SpawnOutcome> best;
  double worst_reply = std::numeric_limits<double>::infinity();
  for (int index = 0; index < core::kCellCount; ++index) {
    const auto position = static_cast<std::size_t>(index);
    if (board[position] != core::kEmptyExponent) {
      continue;
    }
    for (const std::uint8_t exponent :
         {static_cast<std::uint8_t>(1U), static_cast<std::uint8_t>(2U)}) {
      core::Board candidate = board;
      candidate[position] = exponent;
      const double value = ReferenceBestImmediateReplyValue(candidate);
      if (!best.has_value() || value < worst_reply) {
        worst_reply = value;
        best = core::SpawnOutcome{index, exponent};
      }
    }
  }
  return best;
}

void ExpectSpawn(const std::optional<core::SpawnOutcome>& actual,
                 const std::optional<core::SpawnOutcome>& expected) {
  ASSERT_EQ(actual.has_value(), expected.has_value());
  if (actual.has_value()) {
    EXPECT_EQ(actual->cell, expected->cell);
    EXPECT_EQ(actual->exponent, expected->exponent);
  }
}

TEST(AdversarialSpawnerTest, MatchesBruteForceReferenceOnRandomBoards) {
  AdversarialSpawner spawner;
  core::Rng rng(20261226U);
  for (int trial = 0; trial < 100; ++trial) {
    core::Board board{};
    for (std::size_t index = 0; index < board.size(); ++index) {
      if (rng.NextBounded(3U) != 0U) {
        board[index] = static_cast<std::uint8_t>(1U + rng.NextBounded(7U));
      }
    }
    const auto actual = spawner.ChooseSpawn(board);
    const auto expected = ReferenceSpawn(board);
    EXPECT_TRUE(actual.has_value());
    SCOPED_TRACE(trial);
    ExpectSpawn(actual, expected);
  }
}

TEST(AdversarialSpawnerTest, HellOpeningEqualsTheseedsStandardOpening) {
  AdversarialSpawner spawner;
  for (std::uint64_t seed = 0; seed < 100U; ++seed) {
    auto hell = core::Game::New(core::RulesetId::kHellV1, seed, &spawner);
    auto standard = core::Game::New(core::RulesetId::kStdV1, seed);
    ASSERT_TRUE(hell.has_value());
    ASSERT_TRUE(standard.has_value());
    const core::GameSnapshot hell_snapshot = hell->Snapshot();
    const core::GameSnapshot standard_snapshot = standard->Snapshot();
    EXPECT_EQ(hell_snapshot.board, standard_snapshot.board) << "seed=" << seed;
    EXPECT_EQ(hell_snapshot.ruleset, core::RulesetId::kHellV1);
    EXPECT_EQ(hell_snapshot.step_count, 0U);
  }
}

TEST(AdversarialSpawnerTest, GameUsesSpawnerAfterMovesAndUndoRestoresState) {
  AdversarialSpawner spawner;
  auto game = core::Game::New(core::RulesetId::kHellV1, 123U, &spawner);
  ASSERT_TRUE(game.has_value());
  for (int step = 0; step < 30; ++step) {
    const core::GameSnapshot before = game->Snapshot();
    if (before.game_over) {
      break;
    }
    const auto direction = FirstLegalDirection(before.board);
    ASSERT_TRUE(direction.has_value());
    const core::MoveResult merged = core::Move(before.board, direction.value());
    ASSERT_TRUE(merged.moved);
    const auto expected_spawn = spawner.ChooseSpawn(merged.board);
    ASSERT_TRUE(expected_spawn.has_value());
    const core::MoveOutcome outcome = game->ApplyMove(direction.value());
    ASSERT_TRUE(outcome.move.moved);
    ASSERT_TRUE(outcome.spawn.has_value());
    EXPECT_EQ(outcome.spawn->cell, expected_spawn->cell);
    EXPECT_EQ(outcome.spawn->exponent, expected_spawn->exponent);
    core::Board expected_board = merged.board;
    expected_board[static_cast<std::size_t>(expected_spawn->cell)] = expected_spawn->exponent;
    EXPECT_EQ(outcome.snapshot.board, expected_board);
    const core::GameSnapshot after = outcome.snapshot;
    ASSERT_TRUE(game->Undo());
    const core::GameSnapshot restored = game->Snapshot();
    EXPECT_EQ(restored.board, before.board);
    EXPECT_EQ(restored.score, before.score);
    EXPECT_EQ(restored.step_count, before.step_count);
    EXPECT_GT(restored.state_seq, after.state_seq);
    const core::MoveOutcome replayed = game->ApplyMove(direction.value());
    EXPECT_EQ(replayed.snapshot.board, outcome.snapshot.board);
    EXPECT_EQ(replayed.snapshot.score, outcome.snapshot.score);
  }
}

TEST(AdversarialAdvisorTest, RejectsUnsupportedDepthAndSuggestsLegalDeterministicMoves) {
  std::string error;
  EXPECT_FALSE(AdversarialAdvisor::Create(0, &error).has_value());
  EXPECT_TRUE(AdversarialAdvisor::Create(3, nullptr).has_value());
  EXPECT_FALSE(AdversarialAdvisor::Create(4, nullptr).has_value());
  auto first = AdversarialAdvisor::Create(1, &error);
  auto second = AdversarialAdvisor::Create(1, &error);
  ASSERT_TRUE(first.has_value());
  ASSERT_TRUE(second.has_value());
  AdversarialSpawner spawner;
  auto game = core::Game::New(core::RulesetId::kHellV1, 99U, &spawner);
  ASSERT_TRUE(game.has_value());
  for (int step = 0; step < 15; ++step) {
    const core::GameSnapshot snapshot = game->Snapshot();
    if (snapshot.game_over) {
      break;
    }
    const auto direction = first->Suggest(snapshot.board);
    ASSERT_TRUE(direction.has_value());
    EXPECT_TRUE(core::Move(snapshot.board, direction.value()).moved);
    EXPECT_EQ(direction, second->Suggest(snapshot.board));
    const std::size_t undo_depth_before = game->undo_depth();
    const core::GameSnapshot untouched = game->Snapshot();
    EXPECT_EQ(untouched.board, snapshot.board);
    EXPECT_EQ(game->undo_depth(), undo_depth_before);
    ASSERT_TRUE(game->ApplyMove(direction.value()).move.moved);
  }
}

TEST(AdversarialAdvisorTest, DepthTwoIsDeterministicAndLegal) {
  auto first = AdversarialAdvisor::Create(2, nullptr);
  auto second = AdversarialAdvisor::Create(2, nullptr);
  ASSERT_TRUE(first.has_value());
  ASSERT_TRUE(second.has_value());
  AdversarialSpawner spawner;
  auto game = core::Game::New(core::RulesetId::kHellV1, 2026U, &spawner);
  ASSERT_TRUE(game.has_value());
  const core::GameSnapshot snapshot = game->Snapshot();
  const auto a = first->Suggest(snapshot.board);
  const auto b = second->Suggest(snapshot.board);
  ASSERT_TRUE(a.has_value());
  EXPECT_EQ(a, b);
  EXPECT_TRUE(core::Move(snapshot.board, a.value()).moved);
}

TEST(GreedyAdvisorTest, SuggestsALegalMoveAndRejectsTerminalBoard) {
  GreedyAdvisor greedy;
  auto game = core::Game::New(core::RulesetId::kHellV1, 5U);
  ASSERT_FALSE(game.has_value());
  AdversarialSpawner spawner;
  game = core::Game::New(core::RulesetId::kHellV1, 5U, &spawner);
  ASSERT_TRUE(game.has_value());
  const core::GameSnapshot snapshot = game->Snapshot();
  const auto direction = greedy.Suggest(snapshot.board);
  ASSERT_TRUE(direction.has_value());
  EXPECT_TRUE(core::Move(snapshot.board, direction.value()).moved);
  core::Board full_terminal = {1, 2, 1, 2, 2, 1, 2, 1, 1, 2, 1, 2, 2, 1, 2, 1};
  EXPECT_FALSE(greedy.Suggest(full_terminal).has_value());
}

}  // namespace
}  // namespace ai2048::ai
