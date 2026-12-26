#ifndef AI2048_CORE_RNG_H_
#define AI2048_CORE_RNG_H_

#include <cstdint>

namespace ai2048::core {

// SplitMix64 with explicit state: small, deterministic, and serializable.
class Rng {
 public:
  explicit Rng(std::uint64_t seed = 0) noexcept : state_(seed) {}

  [[nodiscard]] std::uint64_t state() const noexcept { return state_; }
  void set_state(std::uint64_t state) noexcept { state_ = state; }

  [[nodiscard]] std::uint64_t NextU64() noexcept {
    state_ += kIncrement;
    std::uint64_t value = state_;
    value = (value ^ (value >> kShiftA)) * kMulA;
    value = (value ^ (value >> kShiftB)) * kMulB;
    return value ^ (value >> kShiftC);
  }

  // Precondition: bound >= 1. Uses rejection sampling so low values are not over-represented.
  [[nodiscard]] std::uint32_t NextBounded(std::uint32_t bound) noexcept {
    if (bound <= 1U) {
      return 0U;
    }
    const std::uint64_t range = bound;
    constexpr std::uint64_t kAllBits = ~std::uint64_t{0};
    const std::uint64_t limit = kAllBits - (kAllBits % range);
    std::uint64_t value = NextU64();
    while (value >= limit) {
      value = NextU64();
    }
    return static_cast<std::uint32_t>(value % range);
  }

 private:
  static constexpr std::uint64_t kIncrement = 0x9E3779B97F4A7C15ULL;
  static constexpr std::uint64_t kMulA = 0xBF58476D1CE4E5B9ULL;
  static constexpr std::uint64_t kMulB = 0x94D049BB133111EBULL;
  static constexpr std::uint32_t kShiftA = 30U;
  static constexpr std::uint32_t kShiftB = 27U;
  static constexpr std::uint32_t kShiftC = 31U;

  std::uint64_t state_;
};

}  // namespace ai2048::core

#endif  // AI2048_CORE_RNG_H_
