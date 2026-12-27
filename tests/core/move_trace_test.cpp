#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

#include "core/board.h"
#include "core/rules.h"

namespace ai2048::core {
namespace {

[[nodiscard]] Board Rebuild(const Board& before, const std::vector<TileMove>& moves) {
  Board next = before;
  for (const TileMove& move : moves) {
    const std::size_t from = static_cast<std::size_t>(move.from_row) * kBoardSize +
                             static_cast<std::size_t>(move.from_col);
    next[from] = kEmptyExponent;
  }
  for (const TileMove& move : moves) {
    if (move.merged) {
      continue;
    }
    const std::size_t to =
        static_cast<std::size_t>(move.to_row) * kBoardSize + static_cast<std::size_t>(move.to_col);
    next[to] = move.exponent;
  }
  return next;
}

TEST(MoveTraceTest, ReportsMergePrimaryAndAbsorbedRecords) {
  Board board{};
  board[0] = 1;
  board[1] = 1;
  board[2] = 2;
  board[3] = 2;
  const std::vector<TileMove> trace = MoveTileTrace(board, Direction::kLeft);
  ASSERT_EQ(trace.size(), 4U);
  EXPECT_EQ(trace[0].from_row, 0U);
  EXPECT_EQ(trace[0].from_col, 0U);
  EXPECT_EQ(trace[0].to_row, 0U);
  EXPECT_EQ(trace[0].to_col, 0U);
  EXPECT_EQ(trace[0].exponent, 2U);
  EXPECT_FALSE(trace[0].merged);
  EXPECT_EQ(trace[1].from_col, 1U);
  EXPECT_EQ(trace[1].to_col, 0U);
  EXPECT_EQ(trace[1].exponent, 1U);
  EXPECT_TRUE(trace[1].merged);
  EXPECT_EQ(trace[2].from_col, 2U);
  EXPECT_EQ(trace[2].to_col, 1U);
  EXPECT_EQ(trace[2].exponent, 3U);
  EXPECT_FALSE(trace[2].merged);
  EXPECT_EQ(trace[3].from_col, 3U);
  EXPECT_EQ(trace[3].to_col, 1U);
  EXPECT_EQ(trace[3].exponent, 2U);
  EXPECT_TRUE(trace[3].merged);
  EXPECT_EQ(Rebuild(board, trace), Move(board, Direction::kLeft).board);
}

TEST(MoveTraceTest, ReconstructsEveryLegalDirectionOnRandomBoards) {
  std::mt19937 rng(20261227U);
  std::uniform_int_distribution<int> roll(0, 10);
  constexpr std::array<Direction, 4> kDirections = {Direction::kUp, Direction::kDown,
                                                    Direction::kLeft, Direction::kRight};
  for (int trial = 0; trial < 1000; ++trial) {
    Board board{};
    for (std::uint8_t& cell : board) {
      const int value = roll(rng);
      cell = static_cast<std::uint8_t>(value < 4 ? 0 : value);
    }
    for (const Direction direction : kDirections) {
      const MoveResult moved = Move(board, direction);
      const std::vector<TileMove> trace = MoveTileTrace(board, direction);
      if (!moved.moved) {
        EXPECT_TRUE(trace.empty());
        continue;
      }
      EXPECT_FALSE(trace.empty());
      EXPECT_EQ(Rebuild(board, trace), moved.board) << "trial=" << trial;
      for (const TileMove& move : trace) {
        const std::size_t from = static_cast<std::size_t>(move.from_row) * kBoardSize +
                                 static_cast<std::size_t>(move.from_col);
        const std::size_t to = static_cast<std::size_t>(move.to_row) * kBoardSize +
                               static_cast<std::size_t>(move.to_col);
        EXPECT_NE(board[from], kEmptyExponent);
        if (move.merged) {
          EXPECT_EQ(move.exponent, board[from]);
        } else {
          EXPECT_EQ(move.exponent, moved.board[to]);
        }
      }
    }
  }
}

TEST(MoveTraceTest, EmptyForInvalidMoveAndIncludesStationaryTiles) {
  Board board{};
  board[0] = 3;
  EXPECT_TRUE(MoveTileTrace(board, Direction::kLeft).empty());
  const std::vector<TileMove> trace = MoveTileTrace(board, Direction::kRight);
  ASSERT_EQ(trace.size(), 1U);
  EXPECT_EQ(trace[0].from_row, 0U);
  EXPECT_EQ(trace[0].from_col, 0U);
  EXPECT_EQ(trace[0].to_row, 0U);
  EXPECT_EQ(trace[0].to_col, 3U);
  EXPECT_EQ(trace[0].exponent, 3U);
  EXPECT_FALSE(trace[0].merged);
}

}  // namespace
}  // namespace ai2048::core
