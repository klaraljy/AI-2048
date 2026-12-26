#ifndef AI2048_BENCH_BENCHMARK_H_
#define AI2048_BENCH_BENCHMARK_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "ai/move_advisor.h"
#include "core/deterministic_spawner.h"
#include "core/ruleset.h"

namespace ai2048::bench {

inline constexpr std::array<std::uint64_t, 7> kReachThresholds = {
    2048ULL, 4096ULL, 8192ULL, 16384ULL, 32768ULL, 65536ULL, 131072ULL};  // NOLINT

struct GameResult {
  std::uint64_t seed = 0;
  std::uint64_t score = 0;
  std::uint64_t max_tile = 0;
  std::uint64_t steps = 0;
  double elapsed_ms = 0;
  double ai_ms = 0;
};

struct ArmSpec {
  std::string name;
  std::string description;
  ai::MoveAdvisor* advisor = nullptr;
  core::RulesetId ruleset = core::RulesetId::kStdV1;
  core::DeterministicSpawner* spawner = nullptr;
};

struct ArmRun {
  std::string name;
  std::string description;
  std::vector<GameResult> games;
  std::vector<std::uint32_t> move_latency_us;
};

[[nodiscard]] std::optional<ArmRun> RunArm(const ArmSpec& spec,
                                           const std::vector<std::uint64_t>& seeds,
                                           std::size_t threads, std::string* error);

struct ArmSummary {
  std::size_t games = 0;
  double mean_score = 0;
  double median_score = 0;
  double p10_score = 0;
  double p90_score = 0;
  std::uint64_t max_tile = 0;
  double avg_steps = 0;
  std::array<double, kReachThresholds.size()> reach_rates{};
  std::uint64_t total_moves = 0;
  double mean_move_us = 0;
  double p50_move_us = 0;
  double p95_move_us = 0;
  double p99_move_us = 0;
};

[[nodiscard]] ArmSummary SummarizeArm(const ArmRun& run);

struct PairedComparison {
  std::string primary;
  std::string baseline;
  std::size_t games = 0;
  double mean_diff = 0;
  double ci95_low = 0;
  double ci95_high = 0;
  bool significant_positive = false;
};

[[nodiscard]] std::optional<PairedComparison> ComparePaired(const ArmRun& primary,
                                                            const ArmRun& baseline,
                                                            std::string* error);

}  // namespace ai2048::bench

#endif  // AI2048_BENCH_BENCHMARK_H_
