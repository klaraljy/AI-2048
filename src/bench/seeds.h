#ifndef AI2048_BENCH_SEEDS_H_
#define AI2048_BENCH_SEEDS_H_

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ai2048::bench {

struct SeedSet {
  std::string name;
  std::string sha256;
  std::vector<std::uint64_t> seeds;
};

[[nodiscard]] std::optional<std::vector<std::uint64_t>> ParseSeedText(std::string_view text,
                                                                      std::string* error);
[[nodiscard]] std::optional<SeedSet> LoadSeedSet(const std::filesystem::path& path,
                                                 std::string* error);

}  // namespace ai2048::bench

#endif  // AI2048_BENCH_SEEDS_H_
