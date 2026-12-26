#include "ai/greedy_advisor.h"

#include <array>
#include <limits>

#include "ai/board_evaluation.h"
#include "core/rules.h"

namespace ai2048::ai {
namespace {

constexpr std::array<core::Direction, 4> kDirections = {
    core::Direction::kUp,
    core::Direction::kRight,
    core::Direction::kDown,
    core::Direction::kLeft,
};

}  // namespace

std::optional<core::Direction> GreedyAdvisor::Suggest(const core::Board& board) {
  double best_value = std::numeric_limits<double>::lowest();
  std::optional<core::Direction> best_direction;
  for (const core::Direction direction : kDirections) {
    const core::MoveResult move = core::Move(board, direction);
    if (!move.moved) {
      continue;
    }
    const double value = EvaluateBoard(move.board);
    if (!best_direction.has_value() || value > best_value) {
      best_value = value;
      best_direction = direction;
    }
  }
  return best_direction;
}

}  // namespace ai2048::ai
