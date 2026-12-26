#ifndef AI2048_CORE_RULES_H_
#define AI2048_CORE_RULES_H_

#include <cstdint>

#include "core/board.h"

namespace ai2048::core {

struct MoveResult {
  bool moved = false;
  Board board{};
  std::uint64_t score_gained = 0;
  bool overflow = false;
};

[[nodiscard]] MoveResult Move(const Board& board, Direction direction) noexcept;
[[nodiscard]] bool HasLegalMove(const Board& board) noexcept;

}  // namespace ai2048::core

#endif  // AI2048_CORE_RULES_H_
