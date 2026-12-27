#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "ai/adversarial_advisor.h"
#include "ai/adversarial_spawner.h"
#include "ai/baseline_advisor.h"
#include "ai/greedy_advisor.h"
#include "ai/hard_hybrid_advisor.h"
#include "ai/hell_exact_advisor.h"
#include "ai/policy_expectimax_advisor.h"
#include "ai/tdl2048_advisor.h"
#include "ai/tdl_adaptive_advisor.h"
#include "bench/benchmark.h"
#include "bench/platform.h"
#include "bench/report.h"
#include "bench/seeds.h"
#include "core/ruleset.h"

#ifndef AI2048_GIT_COMMIT
#define AI2048_GIT_COMMIT "unknown"
#endif
#ifndef AI2048_BUILD_TYPE
#define AI2048_BUILD_TYPE "unknown"
#endif
#ifndef AI2048_APP_VERSION
#define AI2048_APP_VERSION "unknown"
#endif

namespace ai = ai2048::ai;
namespace bench = ai2048::bench;
namespace core = ai2048::core;

namespace {

constexpr int kDefaultDepthPly = 2;
constexpr int kDefaultPolicyDepthPly = 1;
constexpr int kDefaultAdversarialDepthPly = 1;
constexpr int kDefaultAdaptiveBaseDepth = 3;
constexpr int kHybridPolicyDepth = 2;
constexpr int kMinDepthPly = 1;
constexpr int kMaxDepthPly = 12;
constexpr int kMaxExactDepthPly = 5;
constexpr std::size_t kDefaultThreads = 1;
constexpr std::size_t kMaxThreads = 64;
constexpr double kBytesPerMiB = 1048576.0;
constexpr int kDecimalBase = 10;

struct BenchCliOptions {
  std::string ai = "tdl";
  std::string ruleset = "std-v1";
  int depth_ply = kDefaultDepthPly;
  int adaptive_empty_threshold = 8;
  int hybrid_top_k = 2;
  std::size_t threads = kDefaultThreads;
  std::size_t limit = 0;
  std::filesystem::path weights_path;
  std::filesystem::path seeds_path;
  std::filesystem::path out_path;
  bool paired_baseline = false;
  bool paired_greedy = false;
  bool depth_specified = false;
  core::RulesetId ruleset_id = core::RulesetId::kStdV1;
};

void PrintUsage(std::ostream& out) {
  out << "ai2048-cli " << AI2048_APP_VERSION << " (commit " << AI2048_GIT_COMMIT << ")\n";
  out << "Usage:\n";
  out << "  ai2048-cli version\n";
  out << "  ai2048-cli bench --ai "
         "tdl|tdl-adaptive|hard-hybrid|baseline|policy|adversarial|exact --seeds <seed-file> "
         "--out <report.json>\n";
  out << "      [--ruleset std-v1|easy-v1|hard-mix-v1] [--depth N] [--threads 1] [--limit N]\n";
  out << "      [--weights <4x6patt.w>] [--paired-baseline] [--paired-greedy]\n";
  out << "\n";
  out << "AI/ruleset: tdl & baseline -> std-v1; policy -> std-v1/easy-v1/hard-mix-v1;\n";
  out << "            adversarial -> hell-v1 (minimax, depth 1..3); exact -> hell-v1\n";
  out << "            (real deterministic spawner lookahead, depth 1..5); default depth 1.\n";
  out << "            --paired-baseline requires --ai tdl --ruleset std-v1\n";
  out << "            and adds a paired 95% CI against the first-party one-ply baseline.\n";
  out << "            --paired-greedy adds a greedy heuristic arm for --ai adversarial hell-v1.\n";
  out << "            tdl-adaptive uses depth+1 when empties <= --adaptive-empty (default 8).\n";
  out << "            hard-hybrid: TDL top K (--hybrid-k, default 2) re-ranked by real hard chance "
         "Policy depth2.\n";
}

[[nodiscard]] std::string NextValue(const std::span<char*>& args, std::size_t* index,
                                    const std::string& flag) {
  if (*index + 1U >= args.size()) {
    throw std::runtime_error("missing value for " + flag);
  }
  ++(*index);
  return std::string(args[*index]);
}

[[nodiscard]] std::size_t ParseSize(std::string_view text, const std::string& name) {
  std::size_t consumed = 0;
  unsigned long long value = 0;
  try {
    value = std::stoull(std::string(text), &consumed, kDecimalBase);
  } catch (const std::exception&) {
    throw std::runtime_error("invalid " + name + ": " + std::string(text));
  }
  if (consumed != text.size()) {
    throw std::runtime_error("invalid " + name + ": " + std::string(text));
  }
  return static_cast<std::size_t>(value);
}

[[nodiscard]] BenchCliOptions ParseBenchOptions(const std::span<char*>& args) {
  BenchCliOptions options;
  for (std::size_t index = 2U; index < args.size(); ++index) {
    const std::string flag = args[index];
    if (flag == "--ai") {
      options.ai = NextValue(args, &index, flag);
    } else if (flag == "--ruleset") {
      options.ruleset = NextValue(args, &index, flag);
    } else if (flag == "--depth") {
      options.depth_ply = static_cast<int>(ParseSize(NextValue(args, &index, flag), "depth"));
      options.depth_specified = true;
    } else if (flag == "--threads") {
      options.threads = ParseSize(NextValue(args, &index, flag), "threads");
    } else if (flag == "--limit") {
      options.limit = ParseSize(NextValue(args, &index, flag), "limit");
    } else if (flag == "--weights") {
      options.weights_path = NextValue(args, &index, flag);
    } else if (flag == "--adaptive-empty") {
      options.adaptive_empty_threshold =
          static_cast<int>(ParseSize(NextValue(args, &index, flag), "adaptive-empty"));
    } else if (flag == "--hybrid-k") {
      options.hybrid_top_k = static_cast<int>(ParseSize(NextValue(args, &index, flag), "hybrid-k"));
    } else if (flag == "--seeds") {
      options.seeds_path = NextValue(args, &index, flag);
    } else if (flag == "--out") {
      options.out_path = NextValue(args, &index, flag);
    } else if (flag == "--paired-baseline") {
      options.paired_baseline = true;
    } else if (flag == "--paired-greedy") {
      options.paired_greedy = true;
    } else if (flag == "--help" || flag == "-h") {
      PrintUsage(std::cout);
      std::exit(0);
    } else {
      throw std::runtime_error("unknown option: " + flag);
    }
  }
  if (options.ai != "tdl" && options.ai != "tdl-adaptive" && options.ai != "baseline" &&
      options.ai != "policy" && options.ai != "adversarial" && options.ai != "exact" &&
      options.ai != "hard-hybrid") {
    throw std::runtime_error(
        "--ai must be tdl, tdl-adaptive, hard-hybrid, baseline, policy, adversarial, or exact");
  }
  const auto parsed_ruleset = core::ParseRuleset(options.ruleset);
  if (!parsed_ruleset.has_value()) {
    throw std::runtime_error("unknown ruleset: " + options.ruleset);
  }
  options.ruleset_id = *parsed_ruleset;
  if (options.ai == "policy" && !options.depth_specified) {
    options.depth_ply = kDefaultPolicyDepthPly;
  }
  if (options.ai == "adversarial" && !options.depth_specified) {
    options.depth_ply = kDefaultAdversarialDepthPly;
  }
  if (options.ai == "exact" && !options.depth_specified) {
    options.depth_ply = kDefaultAdversarialDepthPly;
  }
  if (options.ai == "tdl-adaptive" && !options.depth_specified) {
    options.depth_ply = kDefaultAdaptiveBaseDepth;
  }
  if (options.ai == "hard-hybrid" && !options.depth_specified) {
    options.depth_ply = kDefaultAdaptiveBaseDepth;
  }
  if (options.ai == "baseline" || options.paired_baseline) {
    if (options.ruleset_id != core::RulesetId::kStdV1) {
      throw std::runtime_error("tdl/baseline/--paired-baseline require --ruleset std-v1");
    }
  } else if (options.ai == "tdl" || options.ai == "tdl-adaptive") {
    // Experimental cross-ruleset arm: TDL's standard expectimax chance does not model
    // easy/hard/hell spawning, but its leaf strength is a useful baseline to measure.
  } else if (options.ai == "policy") {
    if (options.ruleset_id == core::RulesetId::kHellV1) {
      throw std::runtime_error("policy advisor is not for hell-v1; use --ai adversarial");
    }
  } else if (options.ai == "hard-hybrid") {
    if (options.ruleset_id != core::RulesetId::kHardMixV1) {
      throw std::runtime_error("--ai hard-hybrid requires --ruleset hard-mix-v1");
    }
  } else if (options.ai == "adversarial" || options.ai == "exact") {
    if (options.ruleset_id != core::RulesetId::kHellV1) {
      throw std::runtime_error("--ai adversarial/exact requires --ruleset hell-v1");
    }
  }
  if (options.depth_ply < kMinDepthPly || options.depth_ply > kMaxDepthPly) {
    throw std::runtime_error("depth must be in [1, 12]");
  }
  if ((options.ai == "policy" || options.ai == "adversarial") && options.depth_ply > 3) {
    throw std::runtime_error("policy/adversarial depth must be in [1, 3] player moves");
  }
  if (options.ai == "exact" && options.depth_ply > kMaxExactDepthPly) {
    throw std::runtime_error("exact depth must be in [1, 5] player moves");
  }
  if (options.threads == 0U || options.threads > kMaxThreads) {
    throw std::runtime_error("threads must be in [1, 64]");
  }
  if (options.seeds_path.empty() || options.out_path.empty()) {
    throw std::runtime_error("--seeds and --out are required");
  }
  if ((options.ai == "tdl" || options.ai == "tdl-adaptive" || options.paired_baseline) &&
      options.weights_path.empty()) {
    throw std::runtime_error("--weights is required for tdl/tdl-adaptive or --paired-baseline");
  }
  if (options.ai == "hard-hybrid" && options.weights_path.empty()) {
    throw std::runtime_error("--weights is required for hard-hybrid");
  }
  if (options.ai == "hard-hybrid" && (options.hybrid_top_k < 1 || options.hybrid_top_k > 4)) {
    throw std::runtime_error("--hybrid-k must be in [1, 4]");
  }
  if (options.ai != "tdl" && options.paired_baseline) {
    throw std::runtime_error("--paired-baseline requires --ai tdl");
  }
  if (options.paired_greedy && options.paired_baseline) {
    throw std::runtime_error("--paired-baseline and --paired-greedy cannot both be set");
  }
  if (options.paired_greedy &&
      (options.ai != "adversarial" || options.ruleset_id != core::RulesetId::kHellV1)) {
    throw std::runtime_error("--paired-greedy requires --ai adversarial --ruleset hell-v1");
  }
  return options;
}

[[nodiscard]] std::string CompilerLabel() {
  return std::string("GCC ") + __VERSION__ + ", C++ " + std::to_string(__cplusplus);
}

void PrintSummary(const bench::ArmRun& run) {
  const bench::ArmSummary summary = bench::SummarizeArm(run);
  std::cout << "arm=" << run.name << " games=" << summary.games
            << " mean_score=" << summary.mean_score << " median_score=" << summary.median_score
            << " p10=" << summary.p10_score << " p90=" << summary.p90_score
            << " max_tile=" << summary.max_tile << " avg_steps=" << summary.avg_steps
            << " mean_move_us=" << summary.mean_move_us << " p95_move_us=" << summary.p95_move_us
            << " p99_move_us=" << summary.p99_move_us << "\n";
}

int RunBench(const std::span<char*>& args) {
  const BenchCliOptions options = ParseBenchOptions(args);
  const auto start_time = std::chrono::steady_clock::now();
  std::string error;
  auto seed_set = bench::LoadSeedSet(options.seeds_path, &error);
  if (!seed_set.has_value()) {
    std::cerr << "seed set error: " << error << "\n";
    return 1;
  }
  if (options.limit != 0U && seed_set->seeds.size() > options.limit) {
    seed_set->seeds.resize(options.limit);
  }

  std::optional<ai::Tdl2048Advisor> tdl_advisor;
  std::optional<ai::TdlAdaptiveAdvisor> adaptive_advisor;
  std::optional<ai::HardHybridAdvisor> hard_hybrid_advisor;
  std::optional<ai::PolicyExpectimaxAdvisor> policy_advisor;
  std::optional<ai::AdversarialAdvisor> adversarial_advisor;
  std::optional<ai::HellExactAdvisor> exact_advisor;
  ai::BaselineAdvisor baseline_advisor;
  ai::GreedyAdvisor greedy_advisor;
  ai::AdversarialSpawner adversarial_spawner;
  if (options.ai == "tdl" || options.paired_baseline) {
    tdl_advisor =
        ai::Tdl2048Advisor::Create(options.weights_path.string(), options.depth_ply, &error);
    if (!tdl_advisor.has_value()) {
      std::cerr << "TDL advisor error: " << error << "\n";
      return 1;
    }
  }
  if (options.ai == "policy") {
    policy_advisor =
        ai::PolicyExpectimaxAdvisor::Create(options.ruleset_id, options.depth_ply, &error);
    if (!policy_advisor.has_value()) {
      std::cerr << "policy advisor error: " << error << "\n";
      return 1;
    }
  }
  if (options.ai == "tdl-adaptive") {
    adaptive_advisor = ai::TdlAdaptiveAdvisor::Create(options.weights_path.string(),
                                                      options.depth_ply, options.depth_ply + 1,
                                                      options.adaptive_empty_threshold, &error);
    if (!adaptive_advisor.has_value()) {
      std::cerr << "TDL adaptive advisor error: " << error << "\n";
      return 1;
    }
  }
  if (options.ai == "hard-hybrid") {
    hard_hybrid_advisor = ai::HardHybridAdvisor::Create(
        options.ruleset_id, options.weights_path.string(),
        ai::HardHybridConfig{options.depth_ply, kHybridPolicyDepth, options.hybrid_top_k}, &error);
    if (!hard_hybrid_advisor.has_value()) {
      std::cerr << "hard hybrid advisor error: " << error << "\n";
      return 1;
    }
  }
  if (options.ai == "adversarial") {
    adversarial_advisor = ai::AdversarialAdvisor::Create(options.depth_ply, &error);
    if (!adversarial_advisor.has_value()) {
      std::cerr << "adversarial advisor error: " << error << "\n";
      return 1;
    }
  }
  if (options.ai == "exact") {
    exact_advisor = ai::HellExactAdvisor::Create(options.depth_ply, &error);
    if (!exact_advisor.has_value()) {
      std::cerr << "exact advisor error: " << error << "\n";
      return 1;
    }
  }
  const auto load_end = std::chrono::steady_clock::now();
  const std::uint64_t load_ms = static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::milliseconds>(load_end - start_time).count());

  std::vector<bench::ArmSpec> specs;
  if (options.ai == "tdl") {
    if (!tdl_advisor.has_value()) {
      std::cerr << "TDL advisor is not available\n";
      return 1;
    }
    specs.push_back(
        {"tdl2048-4x6patt-expectimax",
         "TDL2048+ commit a99f620 4x6patt expectimax; depth=" + std::to_string(options.depth_ply) +
             "p; per-query cache refresh; high tiles rank-downgraded",
         &*tdl_advisor, options.ruleset_id,
         options.ruleset_id == core::RulesetId::kHellV1 ? &adversarial_spawner : nullptr});
  } else if (options.ai == "tdl-adaptive") {
    if (!adaptive_advisor.has_value()) {
      std::cerr << "TDL adaptive advisor is not available\n";
      return 1;
    }
    specs.push_back(
        {"tdl2048-adaptive-" + std::to_string(options.depth_ply) + "p-empty" +
             std::to_string(options.adaptive_empty_threshold),
         "TDL2048+ 4x6patt expectimax; base=" + std::to_string(options.depth_ply) +
             "p; late=" + std::to_string(options.depth_ply + 1) + "p when empties<=" +
             std::to_string(options.adaptive_empty_threshold) + "; deterministic depth rule",
         &*adaptive_advisor, options.ruleset_id,
         options.ruleset_id == core::RulesetId::kHellV1 ? &adversarial_spawner : nullptr});
  } else if (options.ai == "hard-hybrid") {
    if (!hard_hybrid_advisor.has_value()) {
      std::cerr << "hard hybrid advisor is not available\n";
      return 1;
    }
    specs.push_back(
        {"hard-hybrid-tdl" + std::to_string(options.depth_ply) + "p-policy2-k" +
             std::to_string(options.hybrid_top_k),
         "TDL top K candidates re-ranked by first-party PolicyExpectimax depth2 with real hard "
         "ComputeSpawnWeights",
         &*hard_hybrid_advisor, options.ruleset_id});
  } else if (options.ai == "policy") {
    if (!policy_advisor.has_value()) {
      std::cerr << "policy advisor is not available\n";
      return 1;
    }
    specs.push_back({"policy-expectimax-" + options.ruleset,
                     "first-party PolicyExpectimaxAdvisor; ruleset=" + options.ruleset +
                         "; player plies=" + std::to_string(options.depth_ply) +
                         "; chance enumerates core ComputeSpawnWeights",
                     &*policy_advisor, options.ruleset_id});
  } else if (options.ai == "adversarial") {
    if (!adversarial_advisor.has_value()) {
      std::cerr << "adversarial advisor is not available\n";
      return 1;
    }
    specs.push_back({"adversarial-minimax-hell-v1",
                     "first-party AdversarialAdvisor minimax; player max / spawner min; depth=" +
                         std::to_string(options.depth_ply) + "; deterministic AdversarialSpawner",
                     &*adversarial_advisor, options.ruleset_id, &adversarial_spawner});
  } else if (options.ai == "exact") {
    if (!exact_advisor.has_value()) {
      std::cerr << "exact advisor is not available\n";
      return 1;
    }
    specs.push_back(
        {"hell-exact-spawner-hell-v1",
         "first-party HellExactAdvisor; real deterministic AdversarialSpawner line; depth=" +
             std::to_string(options.depth_ply) + " player moves",
         &*exact_advisor, options.ruleset_id, &adversarial_spawner});
  } else {
    specs.push_back({"first-party-one-ply-baseline",
                     "first-party one-ply expectimax with std-v1 spawn weights and board heuristic",
                     &baseline_advisor, options.ruleset_id});
  }
  if (options.paired_baseline) {
    specs.push_back({"first-party-one-ply-baseline",
                     "first-party one-ply expectimax with std-v1 spawn weights and board heuristic",
                     &baseline_advisor, options.ruleset_id});
  }
  if (options.paired_greedy) {
    specs.push_back({"first-party-greedy-hell-v1",
                     "first-party greedy immediate board-heuristic baseline (no chance model)",
                     &greedy_advisor, options.ruleset_id, &adversarial_spawner});
  }

  std::vector<bench::ArmRun> arms;
  arms.reserve(specs.size());
  for (const bench::ArmSpec& spec : specs) {
    auto run = bench::RunArm(spec, seed_set->seeds, options.threads, &error);
    if (!run.has_value()) {
      std::cerr << "benchmark error: " << error << "\n";
      return 1;
    }
    arms.push_back(std::move(run.value()));
  }

  std::optional<bench::PairedComparison> paired;
  if (options.paired_baseline || options.paired_greedy) {
    paired = bench::ComparePaired(arms[0], arms[1], &error);
    if (!paired.has_value()) {
      std::cerr << "paired comparison error: " << error << "\n";
      return 1;
    }
  }
  const auto end_time = std::chrono::steady_clock::now();
  bench::BenchmarkReport report;
  report.app_version = AI2048_APP_VERSION;
  report.git_commit = AI2048_GIT_COMMIT;
  report.build_type = AI2048_BUILD_TYPE;
  report.compiler = CompilerLabel();
  report.ruleset = options.ruleset;
  report.seed_set_name = seed_set->name;
  report.seed_sha256 = seed_set->sha256;
  report.seed_count = seed_set->seeds.size();
  report.threads = options.threads;
  report.logical_cpus = static_cast<std::size_t>(std::thread::hardware_concurrency());
  report.load_ms = load_ms;
  report.wall_ms = static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count());
  report.peak_working_set_bytes = bench::PeakWorkingSetBytes();
  report.generated_epoch_ms =
      static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                     std::chrono::system_clock::now().time_since_epoch())
                                     .count());
  for (bench::ArmRun& run : arms) {
    PrintSummary(run);
    report.arms.push_back(std::move(run));
  }
  report.paired = paired;
  if (!bench::WriteReportJson(report, options.out_path, &error)) {
    std::cerr << "report write error: " << error << "\n";
    return 1;
  }
  if (paired.has_value()) {
    std::cout << "paired_diff=" << paired->mean_diff << " ci95=[" << paired->ci95_low << ", "
              << paired->ci95_high
              << "] significant_positive=" << (paired->significant_positive ? "true" : "false")
              << "\n";
  }
  std::cout << "report=" << options.out_path.string() << " wall_ms=" << report.wall_ms
            << " load_ms=" << report.load_ms
            << " peak_ws_mb=" << (static_cast<double>(report.peak_working_set_bytes) / kBytesPerMiB)
            << "\n";
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  const std::span<char*> args(argv, static_cast<std::size_t>(argc));
  try {
    if (args.size() < 2U) {
      PrintUsage(std::cout);
      return 2;
    }
    const std::string command = args[1];
    if (command == "--help" || command == "-h" || command == "help") {
      PrintUsage(std::cout);
      return 0;
    }
    if (command == "version") {
      std::cout << "ai2048-cli " << AI2048_APP_VERSION << " commit=" << AI2048_GIT_COMMIT
                << " build=" << AI2048_BUILD_TYPE << " compiler=" << CompilerLabel() << "\n";
      return 0;
    }
    if (command == "bench") {
      return RunBench(args);
    }
    std::cerr << "unknown command: " << command << "\n";
    PrintUsage(std::cerr);
    return 2;
  } catch (const std::exception& exception) {
    std::cerr << "error: " << exception.what() << "\n";
    return 2;
  }
}
