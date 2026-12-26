#include "bench/report.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <system_error>

#include "bench/platform.h"

namespace ai2048::bench {
namespace {

constexpr std::uint32_t kSchemaVersion = 1;
constexpr std::uint32_t kJsonIndent = 2;
constexpr int kDoublePrecision = 12;

void SetError(std::string* error, const std::string& message) {
  if (error != nullptr) {
    *error = message;
  }
}

void WriteJsonString(std::ostream& out, std::string_view value) {
  out << '"';
  for (const char character : value) {
    switch (character) {
      case '\\':
        out << "\\\\";
        break;
      case '"':
        out << "\\\"";
        break;
      case '\n':
        out << "\\n";
        break;
      case '\r':
        out << "\\r";
        break;
      case '\t':
        out << "\\t";
        break;
      default:
        out << character;
        break;
    }
  }
  out << '"';
}

void WriteIndent(std::ostream& out, std::size_t depth) {
  for (std::size_t index = 0; index < depth * kJsonIndent; ++index) {
    out.put(' ');
  }
}

void WriteSummary(std::ostream& out, const ArmSummary& summary, std::size_t depth) {
  out << "{\n";
  WriteIndent(out, depth + 1);
  out << "\"games\": " << summary.games << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"mean_score\": " << summary.mean_score << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"median_score\": " << summary.median_score << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"p10_score\": " << summary.p10_score << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"p90_score\": " << summary.p90_score << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"max_tile\": " << summary.max_tile << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"avg_steps\": " << summary.avg_steps << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"reach_rates\": {";
  for (std::size_t index = 0; index < kReachThresholds.size(); ++index) {
    if (index != 0U) {
      out << ", ";
    }
    out << '"' << kReachThresholds[index] << "\": " << summary.reach_rates[index];
  }
  out << "},\n";
  WriteIndent(out, depth + 1);
  out << "\"total_moves\": " << summary.total_moves << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"mean_move_us\": " << summary.mean_move_us << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"p50_move_us\": " << summary.p50_move_us << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"p95_move_us\": " << summary.p95_move_us << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"p99_move_us\": " << summary.p99_move_us << "\n";
  WriteIndent(out, depth);
  out << '}';
}

void WriteGames(std::ostream& out, const std::vector<GameResult>& games, std::size_t depth) {
  out << "[\n";
  for (std::size_t index = 0; index < games.size(); ++index) {
    const GameResult& game = games[index];
    WriteIndent(out, depth + 1);
    out << "{\"seed\": " << game.seed << ", \"score\": " << game.score
        << ", \"max_tile\": " << game.max_tile << ", \"steps\": " << game.steps
        << ", \"elapsed_ms\": " << game.elapsed_ms << ", \"ai_ms\": " << game.ai_ms << '}';
    if (index + 1U < games.size()) {
      out << ',';
    }
    out << '\n';
  }
  WriteIndent(out, depth);
  out << ']';
}

void WriteArm(std::ostream& out, const ArmRun& arm, std::size_t depth) {
  out << "{\n";
  WriteIndent(out, depth + 1);
  out << "\"name\": ";
  WriteJsonString(out, arm.name);
  out << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"description\": ";
  WriteJsonString(out, arm.description);
  out << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"summary\": ";
  WriteSummary(out, SummarizeArm(arm), depth + 1);
  out << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"games\": ";
  WriteGames(out, arm.games, depth + 1);
  out << '\n';
  WriteIndent(out, depth);
  out << '}';
}

void WritePaired(std::ostream& out, const std::optional<PairedComparison>& paired,
                 std::size_t depth) {
  if (!paired.has_value()) {
    out << "null";
    return;
  }
  const PairedComparison& comparison = paired.value();
  out << "{\n";
  WriteIndent(out, depth + 1);
  out << "\"primary\": ";
  WriteJsonString(out, comparison.primary);
  out << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"baseline\": ";
  WriteJsonString(out, comparison.baseline);
  out << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"games\": " << comparison.games << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"mean_score_diff\": " << comparison.mean_diff << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"ci95_low\": " << comparison.ci95_low << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"ci95_high\": " << comparison.ci95_high << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"significant_positive\": " << (comparison.significant_positive ? "true" : "false")
      << ",\n";
  WriteIndent(out, depth + 1);
  out << "\"method\": \"normal-approx 95% CI over per-seed paired score differences\"\n";
  WriteIndent(out, depth);
  out << '}';
}

void WriteReport(std::ostream& out, const BenchmarkReport& report) {
  out << std::setprecision(kDoublePrecision);
  out << "{\n";
  WriteIndent(out, 1);
  out << "\"schema_version\": " << kSchemaVersion << ",\n";
  WriteIndent(out, 1);
  out << "\"meta\": {\n";
  WriteIndent(out, 2);
  out << "\"app_version\": ";
  WriteJsonString(out, report.app_version);
  out << ",\n";
  WriteIndent(out, 2);
  out << "\"git_commit\": ";
  WriteJsonString(out, report.git_commit);
  out << ",\n";
  WriteIndent(out, 2);
  out << "\"build_type\": ";
  WriteJsonString(out, report.build_type);
  out << ",\n";
  WriteIndent(out, 2);
  out << "\"compiler\": ";
  WriteJsonString(out, report.compiler);
  out << ",\n";
  WriteIndent(out, 2);
  out << "\"ruleset\": ";
  WriteJsonString(out, report.ruleset);
  out << ",\n";
  WriteIndent(out, 2);
  out << "\"seed_set\": {\"name\": ";
  WriteJsonString(out, report.seed_set_name);
  out << ", \"count\": " << report.seed_count << ", \"sha256\": ";
  WriteJsonString(out, report.seed_sha256);
  out << "},\n";
  WriteIndent(out, 2);
  out << "\"threads\": " << report.threads << ",\n";
  WriteIndent(out, 2);
  out << "\"logical_cpus\": " << report.logical_cpus << ",\n";
  WriteIndent(out, 2);
  out << "\"load_ms\": " << report.load_ms << ",\n";
  WriteIndent(out, 2);
  out << "\"wall_ms\": " << report.wall_ms << ",\n";
  WriteIndent(out, 2);
  out << "\"peak_working_set_bytes\": " << report.peak_working_set_bytes << ",\n";
  WriteIndent(out, 2);
  out << "\"generated_epoch_ms\": " << report.generated_epoch_ms << "\n";
  WriteIndent(out, 1);
  out << "},\n";
  WriteIndent(out, 1);
  out << "\"arms\": [\n";
  for (std::size_t index = 0; index < report.arms.size(); ++index) {
    WriteIndent(out, 2);
    WriteArm(out, report.arms[index], 2);
    if (index + 1U < report.arms.size()) {
      out << ',';
    }
    out << '\n';
  }
  WriteIndent(out, 1);
  out << "],\n";
  WriteIndent(out, 1);
  out << "\"paired\": ";
  WritePaired(out, report.paired, 1);
  out << "\n}\n";
}

}  // namespace

bool WriteReportJson(const BenchmarkReport& report, const std::filesystem::path& path,
                     std::string* error) {
  const std::filesystem::path parent = path.parent_path();
  if (!parent.empty()) {
    std::error_code code;
    std::filesystem::create_directories(parent, code);
    if (code) {
      SetError(error, "cannot create report directory: " + code.message());
      return false;
    }
  }
  std::filesystem::path temporary = path;
  temporary += ".tmp";
  {
    std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
    if (!out) {
      SetError(error, "cannot open temporary report: " + temporary.string());
      return false;
    }
    WriteReport(out, report);
    out.flush();
    if (!out.good()) {
      SetError(error, "failed writing temporary report: " + temporary.string());
      return false;
    }
  }
  if (!ReplaceFileAtomically(temporary, path, error)) {
    std::error_code ignored;
    std::filesystem::remove(temporary, ignored);
    return false;
  }
  return true;
}

}  // namespace ai2048::bench
