#ifndef AI2048_BENCH_REPORT_H_
#define AI2048_BENCH_REPORT_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "bench/benchmark.h"

namespace ai2048::bench {

struct BenchmarkReport {
  std::string app_version;
  std::string git_commit;
  std::string build_type;
  std::string compiler;
  std::string ruleset;
  std::string seed_set_name;
  std::string seed_sha256;
  std::size_t seed_count = 0;
  std::size_t threads = 0;
  std::size_t logical_cpus = 0;
  std::uint64_t load_ms = 0;
  std::uint64_t wall_ms = 0;
  std::uint64_t peak_working_set_bytes = 0;
  std::uint64_t generated_epoch_ms = 0;
  std::vector<ArmRun> arms;
  std::optional<PairedComparison> paired;
};

[[nodiscard]] bool WriteReportJson(const BenchmarkReport& report, const std::filesystem::path& path,
                                   std::string* error);

}  // namespace ai2048::bench

#endif  // AI2048_BENCH_REPORT_H_
