#include "bench/seeds.h"

#include <charconv>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "bench/platform.h"

namespace ai2048::bench {
namespace {

[[nodiscard]] std::string_view Trim(std::string_view text) noexcept {
  while (!text.empty() && (text.front() == ' ' || text.front() == '\t' || text.front() == '\r')) {
    text.remove_prefix(1);
  }
  while (!text.empty() && (text.back() == ' ' || text.back() == '\t' || text.back() == '\r')) {
    text.remove_suffix(1);
  }
  return text;
}

void SetError(std::string* error, const std::string& message) {
  if (error != nullptr) {
    *error = message;
  }
}

}  // namespace

std::optional<std::vector<std::uint64_t>> ParseSeedText(std::string_view text, std::string* error) {
  std::vector<std::uint64_t> seeds;
  std::size_t line_number = 0;
  std::size_t offset = 0;
  while (offset <= text.size()) {
    const std::size_t newline = text.find('\n', offset);
    const std::size_t end = newline == std::string_view::npos ? text.size() : newline;
    ++line_number;
    std::string_view line = Trim(text.substr(offset, end - offset));
    const std::size_t comment = line.find('#');
    if (comment != std::string_view::npos) {
      line = Trim(line.substr(0, comment));
    }
    if (!line.empty()) {
      std::uint64_t seed = 0;
      const char* begin = line.data();
      // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic) std::from_chars API
      const char* finish = begin + line.size();
      const auto parsed = std::from_chars(begin, finish, seed);
      if (parsed.ec != std::errc{} || parsed.ptr != finish) {
        SetError(error,
                 "invalid seed at line " + std::to_string(line_number) + ": " + std::string(line));
        return std::nullopt;
      }
      seeds.push_back(seed);
    }
    if (newline == std::string_view::npos) {
      break;
    }
    offset = newline + 1U;
  }
  if (seeds.empty()) {
    SetError(error, "seed set is empty");
    return std::nullopt;
  }
  return seeds;
}

std::optional<SeedSet> LoadSeedSet(const std::filesystem::path& path, std::string* error) {
  std::ifstream stream(path, std::ios::binary);
  if (!stream) {
    SetError(error, "cannot open seed set: " + path.string());
    return std::nullopt;
  }
  const std::string text((std::istreambuf_iterator<char>(stream)),
                         std::istreambuf_iterator<char>());
  if (!stream.good() && !stream.eof()) {
    SetError(error, "cannot read seed set: " + path.string());
    return std::nullopt;
  }
  auto seeds = ParseSeedText(text, error);
  if (!seeds.has_value()) {
    return std::nullopt;
  }
  SeedSet result;
  result.name = path.filename().string();
  result.sha256 = Sha256Hex(text);
  result.seeds = std::move(seeds.value());
  return result;
}

}  // namespace ai2048::bench
