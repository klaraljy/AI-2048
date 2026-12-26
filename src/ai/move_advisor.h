#ifndef AI2048_AI_MOVE_ADVISOR_H_
#define AI2048_AI_MOVE_ADVISOR_H_

#include <optional>

#include "core/board.h"

namespace ai2048::ai {

class MoveAdvisor {
 public:
  MoveAdvisor() = default;
  MoveAdvisor(const MoveAdvisor&) = delete;
  MoveAdvisor& operator=(const MoveAdvisor&) = delete;
  MoveAdvisor(MoveAdvisor&&) noexcept = default;
  MoveAdvisor& operator=(MoveAdvisor&&) noexcept = default;
  virtual ~MoveAdvisor() = default;

  // nullopt means no legal move (terminal board) or a rejected upstream answer.
  [[nodiscard]] virtual std::optional<core::Direction> Suggest(const core::Board& board) = 0;
};

}  // namespace ai2048::ai

#endif  // AI2048_AI_MOVE_ADVISOR_H_
