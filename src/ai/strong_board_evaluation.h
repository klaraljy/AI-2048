#ifndef AI2048_AI_STRONG_BOARD_EVALUATION_H_
#define AI2048_AI_STRONG_BOARD_EVALUATION_H_

#include "core/board.h"

namespace ai2048::ai {

// First-party leaf evaluation for stochastic hard/easy search and adversarial hell search.
// It is intentionally separate from EvaluateBoard: the old simple evaluator remains the
// frozen hell spawner rule and baseline comparison heuristic.
[[nodiscard]] double EvaluateStrongBoard(const core::Board& board) noexcept;

// Separate tuned profile for the adversarial minimax advisor; hell's spawner rule keeps using
// the frozen simple EvaluateBoard, so tuning this profile never changes hell tile generation.
[[nodiscard]] double EvaluateAdversarialBoard(const core::Board& board) noexcept;

}  // namespace ai2048::ai

#endif  // AI2048_AI_STRONG_BOARD_EVALUATION_H_
