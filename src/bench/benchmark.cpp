#include "bench/benchmark.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/board.h"
#include "core/game.h"

namespace ai2048::bench {
namespace {

constexpr std::uint64_t kMaxStepsPerGame = 200000ULL;
constexpr double kNanosecondsPerMillisecond = 1000000.0;
constexpr double kNanosecondsPerMicrosecond = 1000.0;
constexpr double kPercentileP10 = 0.10;
constexpr double kPercentileP50 = 0.50;
constexpr double kPercentileP90 = 0.90;
constexpr double kPercentileP95 = 0.95;
constexpr double kPercentileP99 = 0.99;
constexpr double kZ95 = 1.959963984540054;

void SetError(std::string* error, const std::string& message) {
  if (error != nullptr) {
    *error = message;
  }
}

[[nodiscard]] double Quantile(const std::vector<double>& sorted, double probability) noexcept {
  if (sorted.empty()) {
    return 0.0;
  }
  const double position = probability * static_cast<double>(sorted.size() - 1U);
  const auto lower = static_cast<std::size_t>(position);
  const auto upper = std::min(lower + 1U, sorted.size() - 1U);
  const double fraction = position - static_cast<double>(lower);
  return sorted[lower] * (1.0 - fraction) + sorted[upper] * fraction;
}

[[nodiscard]] double Quantile(const std::vector<std::uint32_t>& sorted,
                              double probability) noexcept {
  if (sorted.empty()) {
    return 0.0;
  }
  const double position = probability * static_cast<double>(sorted.size() - 1U);
  const auto lower = static_cast<std::size_t>(position);
  const auto upper = std::min(lower + 1U, sorted.size() - 1U);
  const double fraction = position - static_cast<double>(lower);
  return static_cast<double>(sorted[lower]) * (1.0 - fraction) +
         static_cast<double>(sorted[upper]) * fraction;
}

struct GameRun {
  GameResult result;
  std::vector<std::uint32_t> latency_us;
};

[[nodiscard]] std::optional<GameRun> RunGame(const ArmSpec& spec, std::uint64_t seed,
                                             std::string* error) {
  auto game = core::Game::New(spec.ruleset, seed, spec.spawner);
  if (!game.has_value()) {
    SetError(error, "could not create core Game for seed " + std::to_string(seed));
    return std::nullopt;
  }
  GameRun run;
  run.result.seed = seed;
  std::uint64_t ai_nanoseconds = 0;
  const auto game_start = std::chrono::steady_clock::now();
  while (true) {
    const core::GameSnapshot snapshot = game->Snapshot();
    if (snapshot.game_over) {
      break;
    }
    if (snapshot.step_count > kMaxStepsPerGame) {
      SetError(error, "game exceeded step safety limit at seed " + std::to_string(seed));
      return std::nullopt;
    }

    const auto ai_start = std::chrono::steady_clock::now();
    const auto direction = spec.advisor->Suggest(snapshot.board);
    const auto ai_end = std::chrono::steady_clock::now();
    const auto elapsed_ns =
        std::chrono::duration_cast<std::chrono::nanoseconds>(ai_end - ai_start).count();
    ai_nanoseconds += static_cast<std::uint64_t>(elapsed_ns);
    const auto microseconds =
        static_cast<std::uint64_t>(static_cast<double>(elapsed_ns) / kNanosecondsPerMicrosecond);
    const auto clamped = std::min<std::uint64_t>(
        microseconds, static_cast<std::uint64_t>(std::numeric_limits<std::uint32_t>::max()));
    run.latency_us.push_back(static_cast<std::uint32_t>(clamped));

    if (!direction.has_value()) {
      SetError(error, "AI returned no direction while game was not over at seed " +
                          std::to_string(seed) + " step " + std::to_string(snapshot.step_count));
      return std::nullopt;
    }
    const core::MoveOutcome outcome = game->ApplyMove(direction.value());
    if (!outcome.move.moved) {
      SetError(error, "AI returned an illegal direction at seed " + std::to_string(seed) +
                          " step " + std::to_string(snapshot.step_count));
      return std::nullopt;
    }
  }
  const auto game_end = std::chrono::steady_clock::now();
  const core::GameSnapshot final_snapshot = game->Snapshot();
  run.result.score = final_snapshot.score;
  run.result.max_tile = core::ExponentToValue(core::MaxExponent(final_snapshot.board));
  run.result.steps = final_snapshot.step_count;
  run.result.elapsed_ms =
      static_cast<double>(
          std::chrono::duration_cast<std::chrono::nanoseconds>(game_end - game_start).count()) /
      kNanosecondsPerMillisecond;
  run.result.ai_ms = static_cast<double>(ai_nanoseconds) / kNanosecondsPerMillisecond;
  return run;
}

}  // namespace

std::optional<ArmRun> RunArm(const ArmSpec& spec, const std::vector<std::uint64_t>& seeds,
                             std::size_t threads, std::string* error) {
  if (spec.advisor == nullptr) {
    SetError(error, "arm has no advisor");
    return std::nullopt;
  }
  if (seeds.empty()) {
    SetError(error, "no seeds to run");
    return std::nullopt;
  }
  if (threads == 0U) {
    threads = 1U;
  }
  std::vector<GameResult> games(seeds.size());
  std::vector<std::vector<std::uint32_t>> worker_latencies(threads);
  std::atomic<std::size_t> next_index{0U};
  std::atomic<bool> failed{false};
  std::mutex error_mutex;
  std::string first_error;

  const auto worker = [&](std::size_t worker_index) {
    auto& latencies = worker_latencies[worker_index];
    while (!failed.load(std::memory_order_relaxed)) {
      const std::size_t index = next_index.fetch_add(1U, std::memory_order_relaxed);
      if (index >= seeds.size()) {
        return;
      }
      std::string game_error;
      auto run = RunGame(spec, seeds[index], &game_error);
      if (!run.has_value()) {
        const std::lock_guard<std::mutex> lock(error_mutex);
        if (first_error.empty()) {
          first_error = game_error;
        }
        failed.store(true, std::memory_order_relaxed);
        return;
      }
      games[index] = run->result;
      latencies.insert(latencies.end(), run->latency_us.begin(), run->latency_us.end());
    }
  };

  if (threads == 1U) {
    worker(0U);
  } else {
    std::vector<std::jthread> workers;
    workers.reserve(threads);
    for (std::size_t worker_index = 0; worker_index < threads; ++worker_index) {
      workers.emplace_back(worker, worker_index);
    }
  }
  if (failed.load()) {
    SetError(error, first_error);
    return std::nullopt;
  }

  ArmRun result;
  result.name = spec.name;
  result.description = spec.description;
  result.games = std::move(games);
  std::size_t total_moves = 0;
  for (const auto& latencies : worker_latencies) {
    total_moves += latencies.size();
  }
  result.move_latency_us.reserve(total_moves);
  for (const auto& latencies : worker_latencies) {
    result.move_latency_us.insert(result.move_latency_us.end(), latencies.begin(), latencies.end());
  }
  return result;
}

ArmSummary SummarizeArm(const ArmRun& run) {
  ArmSummary summary;
  summary.games = run.games.size();
  if (run.games.empty()) {
    return summary;
  }
  std::vector<double> scores;
  scores.reserve(run.games.size());
  double total_score = 0;
  double total_steps = 0;
  for (const GameResult& game : run.games) {
    scores.push_back(static_cast<double>(game.score));
    total_score += static_cast<double>(game.score);
    total_steps += static_cast<double>(game.steps);
    summary.max_tile = std::max(summary.max_tile, game.max_tile);
    for (std::size_t threshold_index = 0; threshold_index < kReachThresholds.size();
         ++threshold_index) {
      if (game.max_tile >= kReachThresholds[threshold_index]) {
        summary.reach_rates[threshold_index] += 1.0;
      }
    }
  }
  std::sort(scores.begin(), scores.end());
  summary.mean_score = total_score / static_cast<double>(run.games.size());
  summary.median_score = Quantile(scores, kPercentileP50);
  summary.p10_score = Quantile(scores, kPercentileP10);
  summary.p90_score = Quantile(scores, kPercentileP90);
  summary.avg_steps = total_steps / static_cast<double>(run.games.size());
  for (double& count : summary.reach_rates) {
    count /= static_cast<double>(run.games.size());
  }

  summary.total_moves = run.move_latency_us.size();
  if (!run.move_latency_us.empty()) {
    std::vector<std::uint32_t> sorted = run.move_latency_us;
    std::sort(sorted.begin(), sorted.end());
    double total_us = 0;
    for (const std::uint32_t value : sorted) {
      total_us += static_cast<double>(value);
    }
    summary.mean_move_us = total_us / static_cast<double>(sorted.size());
    summary.p50_move_us = Quantile(sorted, kPercentileP50);
    summary.p95_move_us = Quantile(sorted, kPercentileP95);
    summary.p99_move_us = Quantile(sorted, kPercentileP99);
  }
  return summary;
}

std::optional<PairedComparison> ComparePaired(const ArmRun& primary, const ArmRun& baseline,
                                              std::string* error) {
  if (primary.games.size() != baseline.games.size()) {
    SetError(error, "paired comparison needs the same number of games");
    return std::nullopt;
  }
  const std::size_t games = primary.games.size();
  if (games < 2U) {
    SetError(error, "paired comparison needs at least two seeds");
    return std::nullopt;
  }
  double sum = 0;
  for (std::size_t index = 0; index < games; ++index) {
    if (primary.games[index].seed != baseline.games[index].seed) {
      SetError(error, "paired comparison game seeds are not aligned");
      return std::nullopt;
    }
    sum += static_cast<double>(primary.games[index].score) -
           static_cast<double>(baseline.games[index].score);
  }
  const double mean = sum / static_cast<double>(games);
  double squared_deviations = 0;
  for (std::size_t index = 0; index < games; ++index) {
    const double diff = static_cast<double>(primary.games[index].score) -
                        static_cast<double>(baseline.games[index].score);
    squared_deviations += (diff - mean) * (diff - mean);
  }
  const double sample_variance = squared_deviations / static_cast<double>(games - 1U);
  const double standard_error = std::sqrt(sample_variance / static_cast<double>(games));
  PairedComparison comparison;
  comparison.primary = primary.name;
  comparison.baseline = baseline.name;
  comparison.games = games;
  comparison.mean_diff = mean;
  comparison.ci95_low = mean - kZ95 * standard_error;
  comparison.ci95_high = mean + kZ95 * standard_error;
  comparison.significant_positive = comparison.ci95_low > 0.0;
  return comparison;
}

}  // namespace ai2048::bench
