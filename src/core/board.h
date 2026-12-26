#ifndef AI2048_CORE_BOARD_H_
#define AI2048_CORE_BOARD_H_

#include <array>
#include <cstdint>
#include <optional>

namespace ai2048::core {

inline constexpr int kBoardSize = 4;
inline constexpr int kCellCount = kBoardSize * kBoardSize;
inline constexpr std::uint8_t kEmptyExponent = 0;
inline constexpr std::uint8_t kMinTileExponent = 1;
// Well above the 131072 (exponent 17) requirement; still explicit, never silently clamped.
inline constexpr std::uint8_t kMaxExponent = 30;

using Board = std::array<std::uint8_t, kCellCount>;

enum class Direction : std::uint8_t {
  kUp = 0,
  kDown = 1,
  kLeft = 2,
  kRight = 3,
};

[[nodiscard]] constexpr std::uint64_t ExponentToValue(std::uint8_t exponent) noexcept {
  return exponent == kEmptyExponent ? 0ULL : (std::uint64_t{1} << exponent);
}

[[nodiscard]] std::optional<std::uint8_t> ValueToExponent(std::uint64_t value) noexcept;
[[nodiscard]] int CountEmptyCells(const Board& board) noexcept;
[[nodiscard]] std::uint8_t MaxExponent(const Board& board) noexcept;
[[nodiscard]] const char* DirectionName(Direction direction) noexcept;

struct EmptyCells {
  std::array<int, kCellCount> indices{};
  int count = 0;
};

[[nodiscard]] EmptyCells CollectEmptyCells(const Board& board) noexcept;

}  // namespace ai2048::core

#endif  // AI2048_CORE_BOARD_H_
