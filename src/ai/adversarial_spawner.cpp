#include "ai/adversarial_spawner.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

#include "ai/board_evaluation.h"
#include "core/rules.h"

namespace ai2048::ai {
namespace {

constexpr double kTerminalValue = -1.0e30;
constexpr std::array<core::Direction, 4> kDirections = {
    core::Direction::kUp,
    core::Direction::kRight,
    core::Direction::kDown,
    core::Direction::kLeft,
};
constexpr std::uint8_t kTwoExponent = 1U;
constexpr std::uint8_t kFourExponent = 2U;

[[nodiscard]] double BestImmediateReplyValue(const core::Board& board) {
  double best = kTerminalValue;
  for (const core::Direction direction : kDirections) {
    const core::MoveResult move = core::Move(board, direction);
    if (!move.moved) {
      continue;
    }
    const double value = EvaluateBoard(move.board);
    if (value > best) {
      best = value;
    }
  }
  return best;
}

}  // namespace

std::optional<core::SpawnOutcome> AdversarialSpawner::ChooseSpawn(const core::Board& board) {
  std::optional<core::SpawnOutcome> best;
  double worst_reply_value = std::numeric_limits<double>::infinity();
  for (int index = 0; index < core::kCellCount; ++index) {
    const auto position = static_cast<std::size_t>(index);
    if (board[position] != core::kEmptyExponent) {
      continue;
    }
    for (const std::uint8_t exponent : {kTwoExponent, kFourExponent}) {
      core::Board candidate = board;
      candidate[position] = exponent;
      const double reply_value = BestImmediateReplyValue(candidate);
      if (!best.has_value() || reply_value < worst_reply_value) {
        worst_reply_value = reply_value;
        best = core::SpawnOutcome{index, exponent};
      }
    }
  }
  return best;
}

}  // namespace ai2048::ai
