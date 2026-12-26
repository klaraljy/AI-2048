#ifndef AI2048_AI_BASELINE_ADVISOR_H_
#define AI2048_AI_BASELINE_ADVISOR_H_

#include <optional>

#include "ai/move_advisor.h"
#include "core/board.h"

namespace ai2048::ai {

// First-party baseline for paired comparisons: one-ply expectimax over the real std-v1
// spawn distribution, with a small deterministic board heuristic. It is intentionally
// modest; the TDL adapter must beat it on the same seeds before AC-003 can pass.
class BaselineAdvisor final : public MoveAdvisor {
 public:
  BaselineAdvisor() = default;

  [[nodiscard]] std::optional<core::Direction> Suggest(const core::Board& board) override;
};

}  // namespace ai2048::ai

#endif  // AI2048_AI_BASELINE_ADVISOR_H_
