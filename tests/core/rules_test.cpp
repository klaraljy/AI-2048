#include "core/rules.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <random>
#include <vector>

#include "core/board.h"

namespace ai2048::core {
namespace {

using RefBoard = std::array<int, kCellCount>;

struct RefResult {
  bool moved = false;
  RefBoard board{};
  std::uint64_t score_gained = 0;
  bool overflow = false;
};

[[nodiscard]] std::size_t RefIndex(int row, int col) {
  return static_cast<std::size_t>(row) * static_cast<std::size_t>(kBoardSize) +
         static_cast<std::size_t>(col);
}

[[nodiscard]] RefBoard ToRef(const Board& board) {
  RefBoard result{};
  for (std::size_t index = 0; index < board.size(); ++index) {
    result[index] = static_cast<int>(board[index]);
  }
  return result;
}

void LineCoordinates(Direction direction, int line_index, int position, int* row, int* col) {
  switch (direction) {
    case Direction::kLeft:
      *row = line_index;
      *col = position;
      return;
    case Direction::kRight:
      *row = line_index;
      *col = kBoardSize - 1 - position;
      return;
    case Direction::kUp:
      *row = position;
      *col = line_index;
      return;
    case Direction::kDown:
      *row = kBoardSize - 1 - position;
      *col = line_index;
      return;
  }
}

// Deliberately simple vector-based reference. Independent from production's fixed arrays.
[[nodiscard]] RefResult RefMove(const RefBoard& input, Direction direction) {
  RefResult result;
  RefBoard next{};
  std::uint64_t score = 0;
  bool overflow = false;

  for (int line_index = 0; line_index < kBoardSize; ++line_index) {
    std::array<int, kBoardSize> raw{};
    for (int position = 0; position < kBoardSize; ++position) {
      int row = 0;
      int col = 0;
      LineCoordinates(direction, line_index, position, &row, &col);
      raw[static_cast<std::size_t>(position)] = input[RefIndex(row, col)];
    }

    std::vector<int> compact;
    compact.reserve(kBoardSize);
    for (const int exponent : raw) {
      if (exponent != 0) {
        compact.push_back(exponent);
      }
    }

    std::vector<int> output;
    output.reserve(kBoardSize);
    std::size_t index = 0;
    while (index < compact.size()) {
      const bool pair = (index + 1 < compact.size()) && (compact[index] == compact[index + 1]);
      if (pair && compact[index] < static_cast<int>(kMaxExponent)) {
        const int merged = compact[index] + 1;
        output.push_back(merged);
        score += std::uint64_t{1} << merged;
        index += 2;
      } else {
        if (pair) {
          overflow = true;
        }
        output.push_back(compact[index]);
        index += 1;
      }
    }

    for (int position = 0; position < kBoardSize; ++position) {
      int row = 0;
      int col = 0;
      LineCoordinates(direction, line_index, position, &row, &col);
      next[RefIndex(row, col)] = (static_cast<std::size_t>(position) < output.size())
                                     ? output[static_cast<std::size_t>(position)]
                                     : 0;
    }
  }

  result.moved = (next != input);
  result.board = next;
  result.score_gained = result.moved ? score : 0;
  result.overflow = overflow;
  return result;
}

void ExpectMatches(const Board& actual_board, const MoveResult& actual, const RefBoard& input,
                   Direction direction) {
  const RefResult expected = RefMove(input, direction);
  EXPECT_EQ(actual.moved, expected.moved) << "direction " << static_cast<int>(direction);
  EXPECT_EQ(actual.score_gained, expected.score_gained)
      << "direction " << static_cast<int>(direction);
  EXPECT_EQ(actual.overflow, expected.overflow) << "direction " << static_cast<int>(direction);
  const RefBoard actual_ref = ToRef(actual.board);
  for (std::size_t index = 0; index < actual_ref.size(); ++index) {
    EXPECT_EQ(actual_ref[index], expected.board[index])
        << "direction " << static_cast<int>(direction) << " cell " << index;
  }
  EXPECT_EQ(actual.board == actual_board, !actual.moved);
}

[[nodiscard]] Board MakeBoard(std::initializer_list<std::uint8_t> cells) {
  Board board{};
  std::copy(cells.begin(), cells.end(), board.begin());
  return board;
}

}  // namespace

TEST(BoardTest, ValueExponentRoundTrip) {
  for (std::uint8_t exponent = kMinTileExponent; exponent <= kMaxExponent; ++exponent) {
    const std::uint64_t value = ExponentToValue(exponent);
    const auto roundtrip = ValueToExponent(value);
    ASSERT_TRUE(roundtrip.has_value());
    if (roundtrip.has_value()) {
      EXPECT_EQ(roundtrip.value(), exponent);
    }
  }
  EXPECT_FALSE(ValueToExponent(0).has_value());
  EXPECT_FALSE(ValueToExponent(3).has_value());
  EXPECT_FALSE(ValueToExponent(std::uint64_t{1} << (kMaxExponent + 1)).has_value());
}

TEST(BoardTest, CountAndCollectEmptyCells) {
  Board board{};
  board[0] = 1;
  board[5] = 2;
  board[15] = 3;
  EXPECT_EQ(CountEmptyCells(board), 13);
  const EmptyCells empty = CollectEmptyCells(board);
  EXPECT_EQ(empty.count, 13);
  EXPECT_EQ(empty.indices[0], 1);
  EXPECT_EQ(empty.indices[1], 2);
  EXPECT_EQ(CollectEmptyCells(board).indices[static_cast<std::size_t>(empty.count - 1)], 14);
  EXPECT_EQ(MaxExponent(board), 3);
}

TEST(RulesTest, KnownMergeExamples) {
  const Board input = MakeBoard({1, 1, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  const MoveResult left = Move(input, Direction::kLeft);
  ASSERT_TRUE(left.moved);
  const Board expected = MakeBoard({2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  EXPECT_EQ(left.board, expected);
  EXPECT_EQ(left.score_gained, 12U);

  const Board four_twos = MakeBoard({1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  const MoveResult merged = Move(four_twos, Direction::kLeft);
  const Board expected_four = MakeBoard({2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  EXPECT_EQ(merged.board, expected_four);
  EXPECT_EQ(merged.score_gained, 8U);
}

TEST(RulesTest, InvalidMoveKeepsBoard) {
  const Board full = MakeBoard({1, 2, 1, 2, 2, 1, 2, 1, 1, 2, 1, 2, 2, 1, 2, 1});
  for (const Direction direction :
       {Direction::kUp, Direction::kDown, Direction::kLeft, Direction::kRight}) {
    const MoveResult result = Move(full, direction);
    EXPECT_FALSE(result.moved);
    EXPECT_EQ(result.board, full);
    EXPECT_EQ(result.score_gained, 0U);
  }
  EXPECT_FALSE(HasLegalMove(full));
}

TEST(RulesTest, ExhaustiveClassicRowStatesLeftMove) {
  for (std::uint32_t raw = 0; raw < 65536U; ++raw) {
    Board board{};
    for (int col = 0; col < kBoardSize; ++col) {
      board[static_cast<std::size_t>(col)] = static_cast<std::uint8_t>(
          (raw >> (8U * 0U + static_cast<std::uint32_t>(col * 4))) & 0xFU);
    }
    const RefBoard input = ToRef(board);
    const MoveResult actual = Move(board, Direction::kLeft);
    ExpectMatches(board, actual, input, Direction::kLeft);
  }
}

TEST(RulesTest, RandomBoardsAllDirectionsAgainstReference) {
  std::mt19937_64 generator(0xC0FFEE1234ULL);
  for (int trial = 0; trial < 1000; ++trial) {
    Board board{};
    for (std::size_t index = 0; index < board.size(); ++index) {
      const std::uint64_t dice = generator();
      board[index] = ((dice % 5U) == 0U)
                         ? kEmptyExponent
                         : static_cast<std::uint8_t>(1U + (dice % (kMaxExponent - 1U)));
    }
    const RefBoard input = ToRef(board);
    for (const Direction direction :
         {Direction::kUp, Direction::kDown, Direction::kLeft, Direction::kRight}) {
      const MoveResult actual = Move(board, direction);
      ExpectMatches(board, actual, input, direction);
    }
    const RefResult up = RefMove(input, Direction::kUp);
    const RefResult down = RefMove(input, Direction::kDown);
    const RefResult left = RefMove(input, Direction::kLeft);
    const RefResult right = RefMove(input, Direction::kRight);
    const bool expected_legal = up.moved || down.moved || left.moved || right.moved;
    EXPECT_EQ(HasLegalMove(board), expected_legal);
  }
}

TEST(RulesTest, OverflowIsExplicitAndNotSilentlyClamped) {
  const Board board = MakeBoard(
      {kMaxExponent, kEmptyExponent, kMaxExponent, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  const MoveResult result = Move(board, Direction::kLeft);
  EXPECT_TRUE(result.overflow);
  EXPECT_TRUE(result.moved);
  EXPECT_EQ(result.board[0], kMaxExponent);
  EXPECT_EQ(result.board[1], kMaxExponent);
  EXPECT_EQ(result.score_gained, 0U);
}

}  // namespace ai2048::core
