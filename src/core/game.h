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

// Rules engine with one active stochastic ruleset. hell-v1 is constructed through its own
// deterministic spawner (M5); New() deliberately returns nullopt for it until then.
class Game {
 public:
  [[nodiscard]] static std::optional<Game> New(RulesetId ruleset, std::uint64_t seed);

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
  void PushHistory(const HistoryEntry& entry);

  RulesetId ruleset_;
  Rng rng_;
  Board board_{};
  std::uint64_t score_ = 0;
  std::uint64_t step_count_ = 0;
  std::uint64_t state_seq_ = 0;
  bool game_over_ = false;
  std::vector<HistoryEntry> history_;
};

}  // namespace ai2048::core

#endif  // AI2048_CORE_GAME_H_
