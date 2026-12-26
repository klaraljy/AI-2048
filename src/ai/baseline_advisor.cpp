#include "ai/baseline_advisor.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <limits>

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
constexpr double kEmptyWeight = 120.0;
constexpr double kExponentWeight = 15.0;
constexpr double kSmoothnessPenalty = 8.0;
constexpr double kCornerBonus = 30.0;
constexpr std::uint8_t kTwoExponent = 1U;
constexpr std::uint8_t kFourExponent = 2U;
constexpr std::size_t kRowStride = static_cast<std::size_t>(core::kBoardSize);

[[nodiscard]] bool IsCorner(int row, int col) noexcept {
  return (row == 0 || row == core::kBoardSize - 1) && (col == 0 || col == core::kBoardSize - 1);
}

[[nodiscard]] double EvaluateBoard(const core::Board& board) noexcept {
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

[[nodiscard]] double ExpectedPostMoveValue(const core::Board& moved_board) noexcept {
  const core::SpawnWeights weights =
      core::ComputeSpawnWeights(moved_board, core::RulesetId::kStdV1);
  if (weights.total_weight == 0 || weights.value_total_weight == 0) {
    return EvaluateBoard(moved_board);
  }
  const double p4 = static_cast<double>(weights.value_four_weight) / weights.value_total_weight;
  const double total_weight = static_cast<double>(weights.total_weight);
  double expected = 0.0;
  for (std::size_t index = 0; index < moved_board.size(); ++index) {
    if (weights.cell_weights[index] == 0) {
      continue;
    }
    const double cell_probability = static_cast<double>(weights.cell_weights[index]) / total_weight;
    core::Board with_two = moved_board;
    with_two[index] = kTwoExponent;
    core::Board with_four = moved_board;
    with_four[index] = kFourExponent;
    const double branch = (1.0 - p4) * EvaluateBoard(with_two) + p4 * EvaluateBoard(with_four);
    expected += cell_probability * branch;
  }
  return expected;
}

}  // namespace

std::optional<core::Direction> BaselineAdvisor::Suggest(const core::Board& board) {
  double best_value = std::numeric_limits<double>::lowest();
  std::optional<core::Direction> best_direction;
  for (const core::Direction direction : kDirections) {
    const core::MoveResult move = core::Move(board, direction);
    if (!move.moved) {
      continue;
    }
    const double value = ExpectedPostMoveValue(move.board);
    if (!best_direction.has_value() || value > best_value) {
      best_value = value;
      best_direction = direction;
    }
  }
  return best_direction;
}

}  // namespace ai2048::ai
