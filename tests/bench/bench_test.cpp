#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "bench/benchmark.h"
#include "bench/platform.h"
#include "bench/seeds.h"

namespace ai2048::bench {
namespace {

[[nodiscard]] ArmRun MakeRun(std::vector<double> scores) {
  ArmRun run;
  run.name = "test-arm";
  for (std::size_t index = 0; index < scores.size(); ++index) {
    GameResult game;
    game.seed = index;
    game.score = static_cast<std::uint64_t>(scores[index]);
    game.max_tile = index == 0U ? 4096U : 2048U;
    game.steps = 10U + index;
    run.games.push_back(game);
  }
  run.move_latency_us = {10U, 20U, 30U, 40U, 50U};
  return run;
}

TEST(PlatformTest, Sha256KnownVector) {
  EXPECT_EQ(Sha256Hex("abc"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  EXPECT_EQ(Sha256Hex(""), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
}

TEST(SeedsTest, ParsesCommentsWhitespaceAndRejectsMalformedText) {
  auto seeds = ParseSeedText("# header\n  0  \n1\n\n  42 # inline\r\n", nullptr);
  ASSERT_TRUE(seeds.has_value());
  EXPECT_EQ(seeds->size(), 3U);
  EXPECT_EQ((*seeds)[0], 0U);
  EXPECT_EQ((*seeds)[1], 1U);
  EXPECT_EQ((*seeds)[2], 42U);

  std::string error;
  EXPECT_FALSE(ParseSeedText("1\nnot-a-seed\n", &error).has_value());
  EXPECT_FALSE(error.empty());
  EXPECT_FALSE(ParseSeedText("# only comments\n", nullptr).has_value());
}

TEST(SummaryTest, ComputesMeanQuantilesReachAndLatency) {
  ArmRun run = MakeRun({10.0, 20.0, 30.0});
  const ArmSummary summary = SummarizeArm(run);
  EXPECT_EQ(summary.games, 3U);
  EXPECT_DOUBLE_EQ(summary.mean_score, 20.0);
  EXPECT_DOUBLE_EQ(summary.median_score, 20.0);
  EXPECT_DOUBLE_EQ(summary.p10_score, 12.0);
  EXPECT_DOUBLE_EQ(summary.p90_score, 28.0);
  EXPECT_EQ(summary.max_tile, 4096U);
  EXPECT_DOUBLE_EQ(summary.avg_steps, 11.0);
  EXPECT_DOUBLE_EQ(summary.reach_rates[0], 1.0);
  EXPECT_DOUBLE_EQ(summary.reach_rates[1], 1.0 / 3.0);
  EXPECT_DOUBLE_EQ(summary.reach_rates[2], 0.0);
  EXPECT_EQ(summary.total_moves, 5U);
  EXPECT_DOUBLE_EQ(summary.mean_move_us, 30.0);
  EXPECT_DOUBLE_EQ(summary.p50_move_us, 30.0);
  EXPECT_DOUBLE_EQ(summary.p95_move_us, 48.0);
  EXPECT_DOUBLE_EQ(summary.p99_move_us, 49.6);
}

TEST(PairedTest, ComputesSignificantPositiveDifference) {
  ArmRun primary = MakeRun({4.0, 6.0, 8.0});
  primary.name = "primary";
  ArmRun baseline = MakeRun({2.0, 2.0, 2.0});
  baseline.name = "baseline";
  std::string error;
  const auto comparison = ComparePaired(primary, baseline, &error);
  ASSERT_TRUE(comparison.has_value());
  EXPECT_DOUBLE_EQ(comparison->mean_diff, 4.0);
  EXPECT_GT(comparison->ci95_low, 0.0);
  EXPECT_LT(comparison->ci95_low, comparison->ci95_high);
  EXPECT_TRUE(comparison->significant_positive);
  EXPECT_EQ(comparison->games, 3U);
}

TEST(PairedTest, RejectsMismatchedGames) {
  ArmRun primary = MakeRun({4.0, 6.0});
  ArmRun baseline = MakeRun({2.0, 2.0, 2.0});
  EXPECT_FALSE(ComparePaired(primary, baseline, nullptr).has_value());
}

}  // namespace
}  // namespace ai2048::bench
