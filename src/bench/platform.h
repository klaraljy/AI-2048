#ifndef AI2048_BENCH_PLATFORM_H_
#define AI2048_BENCH_PLATFORM_H_

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace ai2048::bench {

[[nodiscard]] std::string Sha256Hex(std::string_view data);
[[nodiscard]] std::uint64_t PeakWorkingSetBytes() noexcept;
[[nodiscard]] bool ReplaceFileAtomically(const std::filesystem::path& temporary,
                                         const std::filesystem::path& target, std::string* error);

}  // namespace ai2048::bench

#endif  // AI2048_BENCH_PLATFORM_H_
