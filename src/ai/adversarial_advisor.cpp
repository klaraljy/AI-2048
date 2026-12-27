#include "ai/adversarial_advisor.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

#include "ai/strong_board_evaluation.h"
#include "core/rules.h"

namespace ai2048::ai {
namespace {

constexpr int kMinDepthPly = 1;
constexpr int kMaxDepthPly = 3;
constexpr double kTerminalValue = -1.0e30;
constexpr std::array<core::Direction, 4> kDirections = {
    core::Direction::kUp,
    core::Direction::kRight,
    core::Direction::kDown,
    core::Direction::kLeft,
};

[[nodiscard]] double PlayerValue(const core::Board& board, int remaining_player_moves);

[[nodiscard]] double SpawnerValue(const core::Board& board, int remaining_player_moves) {
  double best = std::numeric_limits<double>::infinity();
  bool has_candidate = false;
  for (int index = 0; index < core::kCellCount; ++index) {
    const auto position = static_cast<std::size_t>(index);
    if (board[position] != core::kEmptyExponent) {
      continue;
    }
    for (const std::uint8_t exponent : {std::uint8_t{1U}, std::uint8_t{2U}}) {
      has_candidate = true;
      core::Board next = board;
      next[position] = exponent;
      const double value = remaining_player_moves > 1
                               ? PlayerValue(next, remaining_player_moves - 1)
                               : EvaluateAdversarialBoard(next);
      if (value < best) {
        best = value;
      }
    }
  }
  if (!has_candidate) {
    return EvaluateAdversarialBoard(board);
  }
  return best;
}

[[nodiscard]] double PlayerValue(const core::Board& board, int remaining_player_moves) {
  double best = kTerminalValue;
  for (const core::Direction direction : kDirections) {
    const core::MoveResult move = core::Move(board, direction);
    if (!move.moved) {
      continue;
    }
    const double value =
        static_cast<double>(move.score_gained) + SpawnerValue(move.board, remaining_player_moves);
    if (value > best) {
      best = value;
    }
  }
  return best;
}

}  // namespace

std::optional<AdversarialAdvisor> AdversarialAdvisor::Create(int depth_ply, std::string* error) {
  if (depth_ply < kMinDepthPly || depth_ply > kMaxDepthPly) {
    if (error != nullptr) {
      *error = "AdversarialAdvisor depth must be in [1, 3] player moves";
    }
    return std::nullopt;
  }
  return AdversarialAdvisor(depth_ply);
}

std::optional<core::Direction> AdversarialAdvisor::Suggest(const core::Board& board) {
  double best_value = std::numeric_limits<double>::lowest();
  std::optional<core::Direction> best_direction;
  for (const core::Direction direction : kDirections) {
    const core::MoveResult move = core::Move(board, direction);
    if (!move.moved) {
      continue;
    }
    const double value =
        static_cast<double>(move.score_gained) + SpawnerValue(move.board, depth_ply_);
    if (!best_direction.has_value() || value > best_value) {
      best_value = value;
      best_direction = direction;
    }
  }
  return best_direction;
}

}  // namespace ai2048::ai
