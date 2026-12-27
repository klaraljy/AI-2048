#include "ai/hell_exact_advisor.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>

#include "ai/adversarial_spawner.h"
#include "ai/strong_board_evaluation.h"
#include "core/rules.h"

namespace ai2048::ai {
namespace {

constexpr int kMinDepthPly = 1;
constexpr int kMaxDepthPly = 7;
constexpr double kTerminalValue = -1.0e30;
constexpr std::size_t kSpawnCacheReserve = 1U << 14U;
constexpr std::size_t kAfterSpawnCacheReserve = 1U << 16U;
constexpr std::size_t kPlayerCacheReserve = 1U << 16U;
constexpr std::array<core::Direction, 4> kDirections = {
    core::Direction::kUp,
    core::Direction::kRight,
    core::Direction::kDown,
    core::Direction::kLeft,
};

struct SearchContext {
  AdversarialSpawner spawner;
  std::unordered_map<std::string, std::optional<core::SpawnOutcome>> spawn_cache;
  std::unordered_map<std::string, double> after_spawn_cache;
  std::unordered_map<std::string, double> player_cache;
};

[[nodiscard]] std::string BoardKey(const core::Board& board) {
  std::string key(board.size(), '\0');
  for (std::size_t index = 0; index < board.size(); ++index) {
    key[index] = static_cast<char>(board[index]);
  }
  return key;
}

[[nodiscard]] std::string PositionKey(const core::Board& board, int remaining_player_moves) {
  std::string key = BoardKey(board);
  key.push_back(static_cast<char>(remaining_player_moves));
  return key;
}

[[nodiscard]] double PlayerValue(const core::Board& board, int remaining_player_moves,
                                 SearchContext& context);

[[nodiscard]] double AfterActualSpawn(const core::Board& board, int remaining_player_moves,
                                      SearchContext& context) {
  const std::string key = PositionKey(board, remaining_player_moves);
  if (const auto cached = context.after_spawn_cache.find(key);
      cached != context.after_spawn_cache.end()) {
    return cached->second;
  }
  const std::string board_key = BoardKey(board);
  auto spawn_found = context.spawn_cache.find(board_key);
  if (spawn_found == context.spawn_cache.end()) {
    spawn_found = context.spawn_cache.emplace(board_key, context.spawner.ChooseSpawn(board)).first;
  }
  const auto& outcome = spawn_found->second;
  if (!outcome.has_value()) {
    const double value = EvaluateAdversarialBoard(board);
    context.after_spawn_cache.emplace(key, value);
    return value;
  }
  core::Board next = board;
  next[static_cast<std::size_t>(outcome->cell)] = outcome->exponent;
  const double value = remaining_player_moves > 1
                           ? PlayerValue(next, remaining_player_moves - 1, context)
                           : EvaluateAdversarialBoard(next);
  context.after_spawn_cache.emplace(key, value);
  return value;
}

[[nodiscard]] double PlayerValue(const core::Board& board, int remaining_player_moves,
                                 SearchContext& context) {
  const std::string key = PositionKey(board, remaining_player_moves);
  if (const auto cached = context.player_cache.find(key); cached != context.player_cache.end()) {
    return cached->second;
  }
  double best = kTerminalValue;
  for (const core::Direction direction : kDirections) {
    const core::MoveResult move = core::Move(board, direction);
    if (!move.moved) {
      continue;
    }
    const double value = static_cast<double>(move.score_gained) +
                         AfterActualSpawn(move.board, remaining_player_moves, context);
    if (value > best) {
      best = value;
    }
  }
  context.player_cache.emplace(key, best);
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
  SearchContext context;
  context.spawn_cache.reserve(kSpawnCacheReserve);
  context.after_spawn_cache.reserve(kAfterSpawnCacheReserve);
  context.player_cache.reserve(kPlayerCacheReserve);
  double best_value = std::numeric_limits<double>::lowest();
  std::optional<core::Direction> best_direction;
  for (const core::Direction direction : kDirections) {
    const core::MoveResult move = core::Move(board, direction);
    if (!move.moved) {
      continue;
    }
    const double value =
        static_cast<double>(move.score_gained) + AfterActualSpawn(move.board, depth_ply_, context);
    if (!best_direction.has_value() || value > best_value) {
      best_value = value;
      best_direction = direction;
    }
  }
  return best_direction;
}

}  // namespace ai2048::ai
