#include "ai/hell_exact_advisor.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

#include "ai/adversarial_spawner.h"
#include "ai/strong_board_evaluation.h"
#include "core/rules.h"

namespace ai2048::ai {
namespace {

constexpr int kMinDepthPly = 1;
constexpr int kMaxDepthPly = 7;
constexpr double kTerminalValue = -1.0e30;
constexpr std::array<core::Direction, 4> kDirections = {
    core::Direction::kUp,
    core::Direction::kRight,
    core::Direction::kDown,
    core::Direction::kLeft,
};

[[nodiscard]] double PlayerValue(const core::Board& board, int remaining_player_moves,
                                 AdversarialSpawner& spawner);

[[nodiscard]] double AfterActualSpawn(const core::Board& board, int remaining_player_moves,
                                      AdversarialSpawner& spawner) {
  const auto outcome = spawner.ChooseSpawn(board);
  if (!outcome.has_value()) {
    return EvaluateAdversarialBoard(board);
  }
  core::Board next = board;
  next[static_cast<std::size_t>(outcome->cell)] = outcome->exponent;
  return remaining_player_moves > 1 ? PlayerValue(next, remaining_player_moves - 1, spawner)
                                    : EvaluateAdversarialBoard(next);
}

[[nodiscard]] double PlayerValue(const core::Board& board, int remaining_player_moves,
                                 AdversarialSpawner& spawner) {
  double best = kTerminalValue;
  for (const core::Direction direction : kDirections) {
    const core::MoveResult move = core::Move(board, direction);
    if (!move.moved) {
      continue;
    }
    const double value = static_cast<double>(move.score_gained) +
                         AfterActualSpawn(move.board, remaining_player_moves, spawner);
    if (value > best) {
      best = value;
    }
  }
  return best;
}

}  // namespace

std::optional<HellExactAdvisor> HellExactAdvisor::Create(int depth_ply, std::string* error) {
  if (depth_ply < kMinDepthPly || depth_ply > kMaxDepthPly) {
    if (error != nullptr) {
      *error = "HellExactAdvisor depth must be in [1, 7] player moves";
    }
    return std::nullopt;
  }
  return HellExactAdvisor(depth_ply);
}

std::optional<core::Direction> HellExactAdvisor::Suggest(const core::Board& board) {
  AdversarialSpawner spawner;
  double best_value = std::numeric_limits<double>::lowest();
  std::optional<core::Direction> best_direction;
  for (const core::Direction direction : kDirections) {
    const core::MoveResult move = core::Move(board, direction);
    if (!move.moved) {
      continue;
    }
    const double value =
        static_cast<double>(move.score_gained) + AfterActualSpawn(move.board, depth_ply_, spawner);
    if (!best_direction.has_value() || value > best_value) {
      best_value = value;
      best_direction = direction;
    }
  }
  return best_direction;
}

}  // namespace ai2048::ai
