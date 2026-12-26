#include "ai/board_evaluation.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>

namespace ai2048::ai {
namespace {

constexpr double kEmptyWeight = 120.0;
constexpr double kExponentWeight = 15.0;
constexpr double kSmoothnessPenalty = 8.0;
constexpr double kCornerBonus = 30.0;
constexpr std::size_t kRowStride = static_cast<std::size_t>(core::kBoardSize);

[[nodiscard]] bool IsCorner(int row, int col) noexcept {
  return (row == 0 || row == core::kBoardSize - 1) && (col == 0 || col == core::kBoardSize - 1);
}

}  // namespace

double EvaluateBoard(const core::Board& board) noexcept {
  double score = static_cast<double>(core::CountEmptyCells(board)) * kEmptyWeight;
  int max_exponent = 0;
  int max_index = -1;
  for (int index = 0; index < core::kCellCount; ++index) {
    const auto position = static_cast<std::size_t>(index);
    const int exponent = static_cast<int>(board[position]);
    score += static_cast<double>(exponent) * kExponentWeight;
    if (exponent > max_exponent) {
      max_exponent = exponent;
      max_index = index;
    }
  }
  for (int row = 0; row < core::kBoardSize; ++row) {
    for (int col = 0; col < core::kBoardSize; ++col) {
      const auto position =
          static_cast<std::size_t>(row) * static_cast<std::size_t>(core::kBoardSize) +
          static_cast<std::size_t>(col);
      const int exponent = static_cast<int>(board[position]);
      if (exponent == 0) {
        continue;
      }
      if (col + 1 < core::kBoardSize) {
        const int right = static_cast<int>(board[position + 1U]);
        if (right != 0) {
          score -= kSmoothnessPenalty * static_cast<double>(std::abs(exponent - right));
        }
      }
      if (row + 1 < core::kBoardSize) {
        const int down = static_cast<int>(board[position + kRowStride]);
        if (down != 0) {
          score -= kSmoothnessPenalty * static_cast<double>(std::abs(exponent - down));
        }
      }
    }
  }
  if (max_index >= 0) {
    const int row = max_index / core::kBoardSize;
    const int col = max_index % core::kBoardSize;
    if (IsCorner(row, col)) {
      score += kCornerBonus;
    }
  }
  return score;
}

}  // namespace ai2048::ai
