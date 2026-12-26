#include "core/rng.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>

namespace ai2048::core {
namespace {

constexpr std::array<std::uint64_t, 4> kSeedZeroGolden = {
    0xE220A8397B1DCDAFULL,
    0x6E789E6AA1B965F4ULL,
    0x06C45D188009454FULL,
    0xF88BB8A8724C81ECULL,
};

}  // namespace

TEST(RngTest, GoldenSequenceSeedZero) {
  Rng rng(0);
  for (const std::uint64_t expected : kSeedZeroGolden) {
    EXPECT_EQ(rng.NextU64(), expected);
  }
}

TEST(RngTest, SameSeedAndStateRestoreAreDeterministic) {
  Rng first(12345);
  Rng second(12345);
  for (int index = 0; index < 100; ++index) {
    EXPECT_EQ(first.NextU64(), second.NextU64());
  }

  const std::uint64_t saved = first.state();
  const std::uint64_t next = first.NextU64();
  first.set_state(saved);
  EXPECT_EQ(first.NextU64(), next);
}

TEST(RngTest, NextBoundedIsInRangeAndReproducible) {
  Rng first(42);
  Rng second(42);
  EXPECT_EQ(first.NextBounded(1), 0U);
  for (int index = 0; index < 1000; ++index) {
    const std::uint32_t value = first.NextBounded(17);
    EXPECT_LT(value, 17U);
    EXPECT_EQ(value, second.NextBounded(17));
  }
}

}  // namespace ai2048::core
