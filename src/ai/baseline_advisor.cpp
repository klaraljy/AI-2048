#include "ai/baseline_advisor.h"

#include <array>
#include <limits>

#include "ai/board_evaluation.h"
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
constexpr std::uint8_t kTwoExponent = 1U;
constexpr std::uint8_t kFourExponent = 2U;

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
