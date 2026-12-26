#include "ai/policy_expectimax_advisor.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

#include "ai/board_evaluation.h"
#include "core/rules.h"
#include "core/spawn_policy.h"

namespace ai2048::ai {
namespace {

constexpr int kMinDepthPly = 1;
constexpr int kMaxDepthPly = 2;
constexpr double kTerminalValue = -1.0e30;
constexpr std::array<core::Direction, 4> kDirections = {
    core::Direction::kUp,
    core::Direction::kRight,
    core::Direction::kDown,
    core::Direction::kLeft,
};
constexpr std::uint8_t kTwoExponent = 1U;
constexpr std::uint8_t kFourExponent = 2U;

[[nodiscard]] double BestPlayerValue(const core::Board& board, int remaining_player_moves,
                                     core::RulesetId ruleset);

[[nodiscard]] double ExpectedAfterSpawnValue(const core::Board& board, int remaining_player_moves,
                                             core::RulesetId ruleset) {
  const core::SpawnWeights weights = core::ComputeSpawnWeights(board, ruleset);
  if (weights.total_weight == 0 || weights.value_total_weight == 0) {
    if (remaining_player_moves > 0) {
      return BestPlayerValue(board, remaining_player_moves, ruleset);
    }
    return EvaluateBoard(board);
  }
  const double p4 = static_cast<double>(weights.value_four_weight) /
                    static_cast<double>(weights.value_total_weight);
  const double total_weight = static_cast<double>(weights.total_weight);
  double expected = 0.0;
  for (std::size_t index = 0; index < board.size(); ++index) {
    if (weights.cell_weights[index] == 0) {
      continue;
    }
    const double probability = static_cast<double>(weights.cell_weights[index]) / total_weight;
    core::Board with_two = board;
    with_two[index] = kTwoExponent;
    core::Board with_four = board;
    with_four[index] = kFourExponent;
    const double two_value = remaining_player_moves > 1
                                 ? BestPlayerValue(with_two, remaining_player_moves - 1, ruleset)
                                 : EvaluateBoard(with_two);
    const double four_value = remaining_player_moves > 1
                                  ? BestPlayerValue(with_four, remaining_player_moves - 1, ruleset)
                                  : EvaluateBoard(with_four);
    expected += probability * ((1.0 - p4) * two_value + p4 * four_value);
  }
  return expected;
}

[[nodiscard]] double BestPlayerValue(const core::Board& board, int remaining_player_moves,
                                     core::RulesetId ruleset) {
  double best = kTerminalValue;
  for (const core::Direction direction : kDirections) {
    const core::MoveResult move = core::Move(board, direction);
    if (!move.moved) {
      continue;
    }
    const double value = ExpectedAfterSpawnValue(move.board, remaining_player_moves, ruleset);
    if (value > best) {
      best = value;
    }
  }
  return best;
}

}  // namespace

std::optional<PolicyExpectimaxAdvisor> PolicyExpectimaxAdvisor::Create(core::RulesetId ruleset,
                                                                       int depth_ply,
                                                                       std::string* error) {
  if (ruleset == core::RulesetId::kHellV1) {
    if (error != nullptr) {
      *error = "PolicyExpectimaxAdvisor is for stochastic rulesets, not hell-v1";
    }
    return std::nullopt;
  }
  if (depth_ply < kMinDepthPly || depth_ply > kMaxDepthPly) {
    if (error != nullptr) {
      *error = "PolicyExpectimaxAdvisor depth must be 1 or 2 player moves";
    }
    return std::nullopt;
  }
  return PolicyExpectimaxAdvisor(ruleset, depth_ply);
}

std::optional<core::Direction> PolicyExpectimaxAdvisor::Suggest(const core::Board& board) {
  double best_value = std::numeric_limits<double>::lowest();
  std::optional<core::Direction> best_direction;
  for (const core::Direction direction : kDirections) {
    const core::MoveResult move = core::Move(board, direction);
    if (!move.moved) {
      continue;
    }
    const double value = ExpectedAfterSpawnValue(move.board, depth_ply_, ruleset_);
    if (!best_direction.has_value() || value > best_value) {
      best_value = value;
      best_direction = direction;
    }
  }
  return best_direction;
}

}  // namespace ai2048::ai
