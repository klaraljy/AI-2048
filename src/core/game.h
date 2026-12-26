#ifndef AI2048_CORE_GAME_H_
#define AI2048_CORE_GAME_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "core/board.h"
#include "core/rng.h"
#include "core/rules.h"
#include "core/ruleset.h"
#include "core/spawn_policy.h"

namespace ai2048::core {

class DeterministicSpawner;

inline constexpr std::size_t kMaxUndoDepth = 1024;

struct GameSnapshot {
  Board board{};
  std::uint64_t score = 0;
  std::uint64_t step_count = 0;
  std::uint64_t state_seq = 0;
  RulesetId ruleset = RulesetId::kStdV1;
  bool game_over = false;
  std::array<bool, 4> legal_directions{};
};

struct MoveOutcome {
  MoveResult move{};
  std::optional<SpawnOutcome> spawn{};
  GameSnapshot snapshot{};
};

// Rules engine with one active ruleset. Stochastic modes own their RNG. hell-v1 opens with two
// standard random tiles and then delegates every post-move spawn to the supplied deterministic
// spawner (which is owned by the caller and must outlive the Game).
class Game {
 public:
  [[nodiscard]] static std::optional<Game> New(
      RulesetId ruleset, std::uint64_t seed, DeterministicSpawner* deterministic_spawner = nullptr);

  [[nodiscard]] MoveOutcome ApplyMove(Direction direction);
  [[nodiscard]] bool Undo();
  [[nodiscard]] GameSnapshot Snapshot() const;
  [[nodiscard]] std::size_t undo_depth() const noexcept { return history_.size(); }

 private:
  struct HistoryEntry {
    Board board{};
    std::uint64_t score = 0;
    std::uint64_t step_count = 0;
    std::uint64_t rng_state = 0;
    bool game_over = false;
  };

  Game(RulesetId ruleset, std::uint64_t seed) noexcept;

  [[nodiscard]] std::optional<SpawnOutcome> SpawnOne() noexcept;
  [[nodiscard]] std::optional<SpawnOutcome> SpawnPostMove() noexcept;
  void PushHistory(const HistoryEntry& entry);

  RulesetId ruleset_;
  Rng rng_;
  DeterministicSpawner* deterministic_spawner_ = nullptr;
  Board board_{};
  std::uint64_t score_ = 0;
  std::uint64_t step_count_ = 0;
  std::uint64_t state_seq_ = 0;
  bool game_over_ = false;
  std::vector<HistoryEntry> history_;
};

}  // namespace ai2048::core

#endif  // AI2048_CORE_GAME_H_
