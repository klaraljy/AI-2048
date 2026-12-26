#include "core/board.h"

#include <cstddef>

namespace ai2048::core {

std::optional<std::uint8_t> ValueToExponent(std::uint64_t value) noexcept {
  if (value <= 1ULL || (value & (value - 1ULL)) != 0ULL) {
    return std::nullopt;
  }
  for (std::uint8_t exponent = kMinTileExponent; exponent <= kMaxExponent; ++exponent) {
    if (ExponentToValue(exponent) == value) {
      return exponent;
    }
  }
  return std::nullopt;
}

int CountEmptyCells(const Board& board) noexcept {
  int count = 0;
  for (const std::uint8_t exponent : board) {
    if (exponent == kEmptyExponent) {
      ++count;
    }
  }
  return count;
}

std::uint8_t MaxExponent(const Board& board) noexcept {
  std::uint8_t result = kEmptyExponent;
  for (const std::uint8_t exponent : board) {
    if (exponent > result) {
      result = exponent;
    }
  }
  return result;
}

const char* DirectionName(Direction direction) noexcept {
  switch (direction) {
    case Direction::kUp:
      return "up";
    case Direction::kDown:
      return "down";
    case Direction::kLeft:
      return "left";
    case Direction::kRight:
      return "right";
  }
  return "unknown";
}

EmptyCells CollectEmptyCells(const Board& board) noexcept {
  EmptyCells result;
  for (std::size_t index = 0; index < board.size(); ++index) {
    if (board[index] == kEmptyExponent) {
      result.indices[static_cast<std::size_t>(result.count)] = static_cast<int>(index);
      ++result.count;
    }
  }
  return result;
}

}  // namespace ai2048::core
