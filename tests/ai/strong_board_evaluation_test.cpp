#include "ai/strong_board_evaluation.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>

#include "core/board.h"

namespace ai2048::ai {
namespace {

[[nodiscard]] core::Board MakeBoard(std::initializer_list<std::uint8_t> cells) {
  core::Board board{};
  std::size_t index = 0;
  for (const std::uint8_t cell : cells) {
    board[index++] = cell;
  }
  return board;
}

TEST(StrongBoardEvaluationTest, PrefersMonotonicSnakeShape) {
  const core::Board good = MakeBoard({
      8,
      8,
      7,
      7,
      5,
      5,
      6,
      6,
      4,
      4,
      3,
      3,
      1,
      1,
      2,
      2,
  });
  const core::Board scrambled = MakeBoard({
      8,
      5,
      7,
      3,
      4,
      8,
      1,
      6,
      2,
      7,
      5,
      4,
      6,
      3,
      2,
      1,
  });
  EXPECT_GT(EvaluateStrongBoard(good), EvaluateStrongBoard(scrambled));
}

TEST(StrongBoardEvaluationTest, RewardsMergePotentialAndCornerAnchor) {
  const core::Board mergeable = MakeBoard({1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  const core::Board not_mergeable = MakeBoard({1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  EXPECT_GT(EvaluateStrongBoard(mergeable), EvaluateStrongBoard(not_mergeable));

  const core::Board corner = MakeBoard({8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  const core::Board middle = MakeBoard({0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  EXPECT_GT(EvaluateStrongBoard(corner), EvaluateStrongBoard(middle));
}

TEST(StrongBoardEvaluationTest, AdversarialProfileAlsoRewardsGoodShape) {
  const core::Board good = MakeBoard({
      8,
      8,
      7,
      7,
      5,
      5,
      6,
      6,
      4,
      4,
      3,
      3,
      1,
      1,
      2,
      2,
  });
  const core::Board scrambled = MakeBoard({
      8,
      5,
      7,
      3,
      4,
      8,
      1,
      6,
      2,
      7,
      5,
      4,
      6,
      3,
      2,
      1,
  });
  EXPECT_GT(EvaluateAdversarialBoard(good), EvaluateAdversarialBoard(scrambled));
}

}  // namespace
}  // namespace ai2048::ai
