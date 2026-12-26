#include "bench/platform.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
// clang-format off
#include <windows.h>
#include <bcrypt.h>
#include <psapi.h>
// clang-format on
#endif

#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace ai2048::bench {

#if defined(_WIN32)
namespace {

struct AlgorithmHandle {
  BCRYPT_ALG_HANDLE value = nullptr;
  AlgorithmHandle() = default;
  AlgorithmHandle(const AlgorithmHandle&) = delete;
  AlgorithmHandle& operator=(const AlgorithmHandle&) = delete;
  AlgorithmHandle(AlgorithmHandle&&) = delete;
  AlgorithmHandle& operator=(AlgorithmHandle&&) = delete;
  ~AlgorithmHandle() {
    if (value != nullptr) {
      static_cast<void>(BCryptCloseAlgorithmProvider(value, 0));
    }
  }
};

struct HashHandle {
  BCRYPT_HASH_HANDLE value = nullptr;
  HashHandle() = default;
  HashHandle(const HashHandle&) = delete;
  HashHandle& operator=(const HashHandle&) = delete;
  HashHandle(HashHandle&&) = delete;
  HashHandle& operator=(HashHandle&&) = delete;
  ~HashHandle() {
    if (value != nullptr) {
      static_cast<void>(BCryptDestroyHash(value));
    }
  }
};

void CheckStatus(NTSTATUS status, const char* what) {
  if (status < 0) {
    throw std::runtime_error(std::string("BCrypt failed: ") + what);
  }
}

}  // namespace

std::string Sha256Hex(std::string_view data) {
  AlgorithmHandle algorithm;
  CheckStatus(BCryptOpenAlgorithmProvider(&algorithm.value, BCRYPT_SHA256_ALGORITHM, nullptr, 0),
              "open SHA256 provider");

  DWORD object_length = 0;
  DWORD property_size = 0;
  CheckStatus(BCryptGetProperty(algorithm.value, BCRYPT_OBJECT_LENGTH,
                                // BCryptGetProperty requires a mutable byte out-buffer.
                                reinterpret_cast<PUCHAR>(&object_length),  // NOLINT
                                sizeof(object_length), &property_size, 0),
              "query SHA256 object length");
  std::vector<unsigned char> object(object_length);

  HashHandle hash;
  CheckStatus(
      BCryptCreateHash(algorithm.value, &hash.value, object.data(), object_length, nullptr, 0, 0),
      "create SHA256 hash");
  std::vector<unsigned char> bytes(data.begin(), data.end());
  CheckStatus(BCryptHashData(hash.value, bytes.data(), static_cast<ULONG>(bytes.size()), 0),
              "hash data");

  constexpr std::size_t kSha256DigestBytes = 32U;
  constexpr unsigned char kLowNibbleMask = 0x0FU;
  constexpr std::string_view kHexDigits = "0123456789abcdef";
  std::array<unsigned char, kSha256DigestBytes> digest{};
  CheckStatus(BCryptFinishHash(hash.value, digest.data(), static_cast<ULONG>(digest.size()), 0),
              "finish SHA256");
  std::string hex;
  hex.reserve(digest.size() * 2U);
  for (const unsigned char byte : digest) {
    hex.push_back(kHexDigits[byte >> 4U]);
    hex.push_back(kHexDigits[byte & kLowNibbleMask]);
  }
  return hex;
}

std::uint64_t PeakWorkingSetBytes() noexcept {
  PROCESS_MEMORY_COUNTERS counters{};
  if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)) == 0) {
    return 0;
  }
  return static_cast<std::uint64_t>(counters.PeakWorkingSetSize);
}

bool ReplaceFileAtomically(const std::filesystem::path& temporary,
                           const std::filesystem::path& target, std::string* error) {
  if (MoveFileExW(temporary.c_str(), target.c_str(),
                  MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0) {
    return true;
  }
  if (error != nullptr) {
    *error =
        "MoveFileExW failed: " + std::system_category().message(static_cast<int>(GetLastError()));
  }
  return false;
}
#else
std::string Sha256Hex(std::string_view) {
  throw std::runtime_error("SHA256 is currently implemented for Windows benchmarks only");
}

std::uint64_t PeakWorkingSetBytes() noexcept { return 0; }

bool ReplaceFileAtomically(const std::filesystem::path&, const std::filesystem::path&,
                           std::string* error) {
  if (error != nullptr) {
    *error = "atomic replace is currently implemented for Windows only";
  }
  return false;
}
#endif

}  // namespace ai2048::bench
