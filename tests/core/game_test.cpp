#include "core/game.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <optional>

#include "core/rules.h"

namespace ai2048::core {
namespace {

constexpr std::array<Direction, 4> kDirections = {Direction::kUp, Direction::kDown,
                                                  Direction::kLeft, Direction::kRight};

[[nodiscard]] int NonEmptyCount(const Board& board) {
  int count = 0;
  for (const std::uint8_t exponent : board) {
    if (exponent != kEmptyExponent) {
      ++count;
    }
  }
  return count;
}

[[nodiscard]] std::optional<Direction> FirstLegalDirection(const GameSnapshot& snapshot) {
  for (const Direction direction : kDirections) {
    if (snapshot.legal_directions[static_cast<std::size_t>(direction)]) {
      return direction;
    }
  }
  return std::nullopt;
}

void ExpectSamePosition(const GameSnapshot& actual, const GameSnapshot& expected) {
  EXPECT_EQ(actual.board, expected.board);
  EXPECT_EQ(actual.score, expected.score);
  EXPECT_EQ(actual.step_count, expected.step_count);
  EXPECT_EQ(actual.ruleset, expected.ruleset);
  EXPECT_EQ(actual.game_over, expected.game_over);
  EXPECT_EQ(actual.legal_directions, expected.legal_directions);
}

}  // namespace

TEST(GameTest, NewRejectsHellUntilItsAdversarialSpawnerExists) {
  EXPECT_FALSE(Game::New(RulesetId::kHellV1, 7).has_value());
}

TEST(GameTest, NewGameStartsWithTwoTilesAndIsDeterministic) {
  for (const RulesetId ruleset : {RulesetId::kStdV1, RulesetId::kEasyV1, RulesetId::kHardMixV1}) {
    const auto first = Game::New(ruleset, 20261226);
    const auto second = Game::New(ruleset, 20261226);
    ASSERT_TRUE(first.has_value());
    ASSERT_TRUE(second.has_value());
    const GameSnapshot first_snapshot = first->Snapshot();
    const GameSnapshot second_snapshot = second->Snapshot();
    ExpectSamePosition(first_snapshot, second_snapshot);
    EXPECT_EQ(NonEmptyCount(first_snapshot.board), 2);
    EXPECT_EQ(first_snapshot.score, 0U);
    EXPECT_EQ(first_snapshot.step_count, 0U);
    EXPECT_EQ(first_snapshot.state_seq, 0U);
    EXPECT_EQ(first_snapshot.ruleset, ruleset);
    EXPECT_FALSE(first_snapshot.game_over);
    EXPECT_EQ(first->undo_depth(), 0U);
    for (const std::uint8_t exponent : first_snapshot.board) {
      EXPECT_TRUE(exponent == kEmptyExponent || exponent == 1U || exponent == 2U);
    }
  }
}

TEST(GameTest, InvalidMoveDoesNotChangeStateOrConsumeRng) {
  std::uint64_t chosen_seed = 0;
  bool found = false;
  for (std::uint64_t seed = 0; seed < 1000U; ++seed) {
    const auto game = Game::New(RulesetId::kStdV1, seed);
    if (!game.has_value()) {
      continue;
    }
    const GameSnapshot snapshot = game->Snapshot();
    for (const Direction direction : kDirections) {
      if (!snapshot.legal_directions[static_cast<std::size_t>(direction)]) {
        chosen_seed = seed;
        found = true;
        break;
      }
    }
    if (found) {
      break;
    }
  }
  ASSERT_TRUE(found);

  auto control = Game::New(RulesetId::kStdV1, chosen_seed);
  auto tested = Game::New(RulesetId::kStdV1, chosen_seed);
  ASSERT_TRUE(control.has_value());
  ASSERT_TRUE(tested.has_value());

  const GameSnapshot before = tested->Snapshot();
  std::optional<Direction> invalid;
  for (const Direction direction : kDirections) {
    if (!before.legal_directions[static_cast<std::size_t>(direction)] && !invalid.has_value()) {
      invalid = direction;
    }
  }
  ASSERT_TRUE(invalid.has_value());
  const MoveOutcome outcome = tested->ApplyMove(invalid.value());
  EXPECT_FALSE(outcome.move.moved);
  EXPECT_FALSE(outcome.spawn.has_value());
  ExpectSamePosition(outcome.snapshot, before);
  EXPECT_EQ(outcome.snapshot.state_seq, before.state_seq);
  EXPECT_EQ(tested->undo_depth(), 0U);

  for (int step = 0; step < 20; ++step) {
    const GameSnapshot current = control->Snapshot();
    const auto direction = FirstLegalDirection(current);
    if (!direction.has_value()) {
      break;
    }
    const MoveOutcome a = control->ApplyMove(direction.value());
    const MoveOutcome b = tested->ApplyMove(direction.value());
    EXPECT_TRUE(a.move.moved);
    EXPECT_TRUE(b.move.moved);
    ExpectSamePosition(a.snapshot, b.snapshot);
  }
}

TEST(GameTest, LegalMoveAppliesSpawnAndUpdatesSnapshot) {
  auto game = Game::New(RulesetId::kStdV1, 12345);
  ASSERT_TRUE(game.has_value());
  const GameSnapshot before = game->Snapshot();
  const auto direction = FirstLegalDirection(before);
  ASSERT_TRUE(direction.has_value());
  const MoveOutcome outcome = game->ApplyMove(direction.value());
  ASSERT_TRUE(outcome.move.moved);
  ASSERT_TRUE(outcome.spawn.has_value());

  const SpawnOutcome spawn = outcome.spawn.value();
  EXPECT_EQ(outcome.move.board[static_cast<std::size_t>(spawn.cell)], kEmptyExponent);
  Board expected_board = outcome.move.board;
  expected_board[static_cast<std::size_t>(spawn.cell)] = spawn.exponent;
  EXPECT_EQ(outcome.snapshot.board, expected_board);
  EXPECT_EQ(outcome.snapshot.score, before.score + outcome.move.score_gained);
  EXPECT_EQ(outcome.snapshot.step_count, before.step_count + 1U);
  EXPECT_EQ(outcome.snapshot.state_seq, before.state_seq + 1U);
  EXPECT_EQ(game->undo_depth(), 1U);
}

TEST(GameTest, UndoRestoresRngAndReplayingTheSameMoveReproducesTheState) {
  auto game = Game::New(RulesetId::kStdV1, 12345);
  ASSERT_TRUE(game.has_value());
  const auto start = FirstLegalDirection(game->Snapshot());
  ASSERT_TRUE(start.has_value());
  const MoveOutcome first_move = game->ApplyMove(start.value());
  EXPECT_TRUE(first_move.move.moved);

  const GameSnapshot before_second = game->Snapshot();
  const auto direction = FirstLegalDirection(before_second);
  ASSERT_TRUE(direction.has_value());
  const MoveOutcome applied = game->ApplyMove(direction.value());
  const GameSnapshot changed = game->Snapshot();

  ASSERT_TRUE(game->Undo());
  const GameSnapshot restored = game->Snapshot();
  ExpectSamePosition(restored, before_second);
  EXPECT_GT(restored.state_seq, changed.state_seq);
  EXPECT_EQ(game->undo_depth(), 1U);

  const MoveOutcome replayed = game->ApplyMove(direction.value());
  EXPECT_EQ(replayed.snapshot.board, changed.board);
  EXPECT_EQ(replayed.snapshot.score, changed.score);
  EXPECT_EQ(replayed.snapshot.step_count, changed.step_count);
  EXPECT_EQ(replayed.snapshot.game_over, changed.game_over);
  EXPECT_EQ(applied.snapshot.board, replayed.snapshot.board);
  EXPECT_EQ(game->undo_depth(), 2U);
  EXPECT_TRUE(game->Undo());
  EXPECT_TRUE(game->Undo());
  EXPECT_FALSE(game->Undo());
}

TEST(GameTest, DeterministicReplayForEveryStochasticRuleset) {
  for (const RulesetId ruleset : {RulesetId::kStdV1, RulesetId::kEasyV1, RulesetId::kHardMixV1}) {
    auto first = Game::New(ruleset, 777U);
    auto second = Game::New(ruleset, 777U);
    ASSERT_TRUE(first.has_value());
    ASSERT_TRUE(second.has_value());
    for (int step = 0; step < 60; ++step) {
      const auto direction = FirstLegalDirection(first->Snapshot());
      if (!direction.has_value()) {
        break;
      }
      const MoveOutcome a = first->ApplyMove(direction.value());
      const MoveOutcome b = second->ApplyMove(direction.value());
      EXPECT_TRUE(a.move.moved);
      EXPECT_TRUE(b.move.moved);
      ExpectSamePosition(a.snapshot, b.snapshot);
      EXPECT_EQ(a.snapshot.state_seq, b.snapshot.state_seq);
    }
  }
}

}  // namespace ai2048::core
