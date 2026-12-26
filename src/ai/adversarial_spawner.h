#ifndef AI2048_AI_ADVERSARIAL_SPAWNER_H_
#define AI2048_AI_ADVERSARIAL_SPAWNER_H_

#include "core/deterministic_spawner.h"

namespace ai2048::ai {

// hell-v1 deterministic spawner. For every empty cell (row-major) and value 2 then 4, evaluate
// the player's best immediate legal reply with EvaluateBoard and choose the candidate that
// minimizes that value. Ties keep the first candidate in that enumeration order.
class AdversarialSpawner final : public core::DeterministicSpawner {
 public:
  AdversarialSpawner() = default;
  [[nodiscard]] std::optional<core::SpawnOutcome> ChooseSpawn(const core::Board& board) override;
};

}  // namespace ai2048::ai

#endif  // AI2048_AI_ADVERSARIAL_SPAWNER_H_
