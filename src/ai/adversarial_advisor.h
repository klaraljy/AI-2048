#ifndef AI2048_AI_ADVERSARIAL_ADVISOR_H_
#define AI2048_AI_ADVERSARIAL_ADVISOR_H_

#include <optional>
#include <string>

#include "ai/move_advisor.h"
#include "core/board.h"

namespace ai2048::ai {

// hell-v1 only: deterministic minimax over player max nodes and spawner min nodes. The
// opponent nodes enumerate the same (cell, 2/4) candidate set as AdversarialSpawner and use
// the shared EvaluateBoard heuristic. It never uses undo or a stochastic chance model.
class AdversarialAdvisor final : public MoveAdvisor {
 public:
  [[nodiscard]] static std::optional<AdversarialAdvisor> Create(int depth_ply, std::string* error);

  [[nodiscard]] std::optional<core::Direction> Suggest(const core::Board& board) override;
  [[nodiscard]] int depth_ply() const noexcept { return depth_ply_; }

 private:
  explicit AdversarialAdvisor(int depth_ply) noexcept : depth_ply_(depth_ply) {}

  int depth_ply_;
};

}  // namespace ai2048::ai

#endif  // AI2048_AI_ADVERSARIAL_ADVISOR_H_
