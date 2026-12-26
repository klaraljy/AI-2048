#ifndef AI2048_AI_BOARD_EVALUATION_H_
#define AI2048_AI_BOARD_EVALUATION_H_

#include "core/board.h"

namespace ai2048::ai {

// Deterministic light-weight heuristic shared by the first-party advisors.
[[nodiscard]] double EvaluateBoard(const core::Board& board) noexcept;

}  // namespace ai2048::ai

#endif  // AI2048_AI_BOARD_EVALUATION_H_
