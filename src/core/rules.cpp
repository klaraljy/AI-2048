#include "core/rules.h"

#include <array>
#include <cstddef>
#include <vector>

namespace ai2048::core {
namespace {

using Line = std::array<std::uint8_t, kBoardSize>;

struct LineResult {
  Line cells{};
  std::uint64_t score = 0;
  bool overflow = false;
};

[[nodiscard]] LineResult CollapseLine(const Line& line) noexcept {
  Line compact{};
  int count = 0;
  for (std::size_t index = 0; index < line.size(); ++index) {
    if (line[index] != kEmptyExponent) {
      compact[static_cast<std::size_t>(count)] = line[index];
      ++count;
    }
  }

  LineResult result;
  int out = 0;
  int index = 0;
  while (index < count) {
    const auto position = static_cast<std::size_t>(index);
    const std::uint8_t exponent = compact[position];
    const std::size_t next_position = position + 1U;
    const bool pair = (index + 1 < count) && compact[next_position] == exponent;
    if (pair && exponent < kMaxExponent) {
      const auto merged = static_cast<std::uint8_t>(exponent + 1U);
      result.cells[static_cast<std::size_t>(out)] = merged;
      ++out;
      result.score += ExponentToValue(merged);
      index += 2;
      continue;
    }
    if (pair) {
      result.overflow = true;
    }
    result.cells[static_cast<std::size_t>(out)] = exponent;
    ++out;
    ++index;
  }
  return result;
}

[[nodiscard]] std::size_t CellIndex(int row, int col) noexcept {
  return static_cast<std::size_t>(row) * static_cast<std::size_t>(kBoardSize) +
         static_cast<std::size_t>(col);
}

[[nodiscard]] Line ReadLine(const Board& board, Direction direction, int line_index) noexcept {
  Line line{};
  for (int position = 0; position < kBoardSize; ++position) {
    int row = 0;
    int col = 0;
    switch (direction) {
      case Direction::kLeft:
        row = line_index;
        col = position;
        break;
      case Direction::kRight:
        row = line_index;
        col = kBoardSize - 1 - position;
        break;
      case Direction::kUp:
        row = position;
        col = line_index;
        break;
      case Direction::kDown:
        row = kBoardSize - 1 - position;
        col = line_index;
        break;
    }
    line[static_cast<std::size_t>(position)] = board[CellIndex(row, col)];
  }
  return line;
}

struct CellCoordinate {
  std::uint8_t row = 0;
  std::uint8_t col = 0;
};

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
[[nodiscard]] CellCoordinate CellForOrder(Direction direction, int line_index,
                                          int position) noexcept {
  int row = 0;
  int col = 0;
  switch (direction) {
    case Direction::kLeft:
      row = line_index;
      col = position;
      break;
    case Direction::kRight:
      row = line_index;
      col = kBoardSize - 1 - position;
      break;
    case Direction::kUp:
      row = position;
      col = line_index;
      break;
    case Direction::kDown:
      row = kBoardSize - 1 - position;
      col = line_index;
      break;
  }
  return CellCoordinate{static_cast<std::uint8_t>(row), static_cast<std::uint8_t>(col)};
}

void WriteLine(Board& board, Direction direction, int line_index, const Line& line) noexcept {
  for (int position = 0; position < kBoardSize; ++position) {
    int row = 0;
    int col = 0;
    switch (direction) {
      case Direction::kLeft:
        row = line_index;
        col = position;
        break;
      case Direction::kRight:
        row = line_index;
        col = kBoardSize - 1 - position;
        break;
      case Direction::kUp:
        row = position;
        col = line_index;
        break;
      case Direction::kDown:
        row = kBoardSize - 1 - position;
        col = line_index;
        break;
    }
    board[CellIndex(row, col)] = line[static_cast<std::size_t>(position)];
  }
}

}  // namespace

MoveResult Move(const Board& board, Direction direction) noexcept {
  MoveResult result;
  result.board = board;

  Board next{};
  std::uint64_t total_score = 0;
  bool overflow = false;
  for (int line_index = 0; line_index < kBoardSize; ++line_index) {
    const LineResult collapsed = CollapseLine(ReadLine(board, direction, line_index));
    WriteLine(next, direction, line_index, collapsed.cells);
    total_score += collapsed.score;
    overflow = overflow || collapsed.overflow;
  }

  result.moved = (next != board);
  result.overflow = overflow;
  result.score_gained = result.moved ? total_score : 0;
  if (result.moved) {
    result.board = next;
  }
  return result;
}

std::vector<TileMove> MoveTileTrace(const Board& board, Direction direction) {
  if (!Move(board, direction).moved) {
    return {};
  }
  struct Entry {
    std::uint8_t exponent = 0;
    int position = 0;
  };
  std::vector<TileMove> moves;
  moves.reserve(static_cast<std::size_t>(kBoardSize) * static_cast<std::size_t>(kBoardSize));
  for (int line_index = 0; line_index < kBoardSize; ++line_index) {
    const Line line = ReadLine(board, direction, line_index);
    std::array<Entry, kBoardSize> entries{};
    int count = 0;
    for (int position = 0; position < kBoardSize; ++position) {
      const auto index = static_cast<std::size_t>(position);
      if (line[index] != kEmptyExponent) {
        entries[static_cast<std::size_t>(count)] = Entry{line[index], position};
        ++count;
      }
    }
    int out = 0;
    int index = 0;
    while (index < count) {
      const Entry& current = entries[static_cast<std::size_t>(index)];
      const std::size_t next_index = static_cast<std::size_t>(index) + 1U;
      const bool pair = (next_index < static_cast<std::size_t>(count)) &&
                        entries[next_index].exponent == current.exponent &&
                        current.exponent < kMaxExponent;
      const CellCoordinate destination = CellForOrder(direction, line_index, out);
      const CellCoordinate source = CellForOrder(direction, line_index, current.position);
      if (pair) {
        const Entry& absorbed = entries[next_index];
        const CellCoordinate absorbed_source =
            CellForOrder(direction, line_index, absorbed.position);
        moves.push_back(TileMove{source.row, source.col, destination.row, destination.col,
                                 static_cast<std::uint8_t>(current.exponent + 1U), false});
        moves.push_back(TileMove{absorbed_source.row, absorbed_source.col, destination.row,
                                 destination.col, absorbed.exponent, true});
        index += 2;
      } else {
        moves.push_back(TileMove{source.row, source.col, destination.row, destination.col,
                                 current.exponent, false});
        ++index;
      }
      ++out;
    }
  }
  return moves;
}

bool HasLegalMove(const Board& board) noexcept {
  constexpr std::array<Direction, 4> kDirections = {Direction::kUp, Direction::kDown,
                                                    Direction::kLeft, Direction::kRight};
  for (const Direction direction : kDirections) {
    if (Move(board, direction).moved) {
      return true;
    }
  }
  return false;
}

}  // namespace ai2048::core
