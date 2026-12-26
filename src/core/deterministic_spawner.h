#ifndef AI2048_CORE_DETERMINISTIC_SPAWNER_H_
#define AI2048_CORE_DETERMINISTIC_SPAWNER_H_

#include <optional>

#include "core/board.h"
#include "core/spawn_policy.h"

namespace ai2048::core {

// Core-owned extension point for deterministic rulesets (hell-v1). The AI layer supplies the
// implementation; Game applies the returned tile without knowing the search heuristic.
class DeterministicSpawner {
 public:
  DeterministicSpawner() = default;
  DeterministicSpawner(const DeterministicSpawner&) = delete;
  DeterministicSpawner& operator=(const DeterministicSpawner&) = delete;
  DeterministicSpawner(DeterministicSpawner&&) = delete;
  DeterministicSpawner& operator=(DeterministicSpawner&&) = delete;
  virtual ~DeterministicSpawner() = default;

  // board is the state immediately after the player's move/merge. Must not mutate it.
  [[nodiscard]] virtual std::optional<SpawnOutcome> ChooseSpawn(const Board& board) = 0;
};

}  // namespace ai2048::core

#endif  // AI2048_CORE_DETERMINISTIC_SPAWNER_H_
