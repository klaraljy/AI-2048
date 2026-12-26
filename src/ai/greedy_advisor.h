#ifndef AI2048_AI_GREEDY_ADVISOR_H_
#define AI2048_AI_GREEDY_ADVISOR_H_

#include <optional>

#include "ai/move_advisor.h"
#include "core/board.h"

namespace ai2048::ai {

// Deterministic immediate-reward baseline used for hell-v1 paired comparisons. It does not
// model the opponent's spawn policy; it simply picks the legal move with the best post-move
// EvaluateBoard value.
class GreedyAdvisor final : public MoveAdvisor {
 public:
  GreedyAdvisor() = default;
  [[nodiscard]] std::optional<core::Direction> Suggest(const core::Board& board) override;
};

}  // namespace ai2048::ai

#endif  // AI2048_AI_GREEDY_ADVISOR_H_
