#ifndef AI2048_CORE_RULES_H_
#define AI2048_CORE_RULES_H_

#include <cstdint>
#include <vector>

#include "core/board.h"

namespace ai2048::core {

struct MoveResult {
  bool moved = false;
  Board board{};
  std::uint64_t score_gained = 0;
  bool overflow = false;
};

struct TileMove {
  std::uint8_t from_row = 0;
  std::uint8_t from_col = 0;
  std::uint8_t to_row = 0;
  std::uint8_t to_col = 0;
  std::uint8_t exponent = 0;
  bool merged = false;
};

[[nodiscard]] MoveResult Move(const Board& board, Direction direction) noexcept;
// Presentation-only trajectory for one legal move (empty when the move is invalid).
// A merged pair has one primary record with the resulting exponent and one absorbed record
// with merged=true and the pre-merge exponent. Stationary tiles are included with from==to.
[[nodiscard]] std::vector<TileMove> MoveTileTrace(const Board& board, Direction direction);
[[nodiscard]] bool HasLegalMove(const Board& board) noexcept;

}  // namespace ai2048::core

#endif  // AI2048_CORE_RULES_H_
