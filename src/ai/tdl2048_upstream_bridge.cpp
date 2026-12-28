// Isolated bridge to the unmodified TDL2048+ monolith (MIT).
// This translation unit intentionally includes the upstream .cpp (with main renamed), so it
// is compiled with warnings disabled; evaluation/validation lives in src/core and tests.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <limits>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

#if defined(__ANDROID__)
#include <android/asset_manager.h>
#endif

#include "ai/tdl2048_bridge.h"

#define main ai2048_tdl2048_renamed_main
#include "../../third_party/tdl2048/2048.cpp"
#undef main

namespace ai2048::ai::tdl_bridge {
namespace {

std::mutex g_mutex;
bool g_loaded = false;
std::string g_loaded_path;
#if defined(__ANDROID__)
constexpr const char* kAndroidWeightsAsset = "weights/4x6patt-q8-b16.bin";
AAssetManager* g_android_asset_manager = nullptr;
#endif

void SetError(std::string* error, const std::string& message) {
  if (error != nullptr) {
    *error = message;
  }
}

[[nodiscard]] std::uint32_t ReadLittleEndian32(const std::uint8_t* bytes) noexcept {
  return static_cast<std::uint32_t>(bytes[0]) | (static_cast<std::uint32_t>(bytes[1]) << 8U) |
         (static_cast<std::uint32_t>(bytes[2]) << 16U) |
         (static_cast<std::uint32_t>(bytes[3]) << 24U);
}

[[nodiscard]] std::string DecodePackedWeightSign(const std::uint8_t* raw_name,
                                                 std::uint64_t length) {
  if (raw_name[6] == 0U && raw_name[7] == 0U) {
    const std::uint32_t sign = ReadLittleEndian32(raw_name);
    std::uint32_t width =
        static_cast<std::uint32_t>(raw_name[4]) | (static_cast<std::uint32_t>(raw_name[5]) << 8U);
    if (width == 0U) {
      width = moporgic::math::lg64(length) >> 2U;
    }
    std::ostringstream output;
    output << std::hex << std::setfill('0') << std::setw(static_cast<int>(width)) << sign;
    return output.str();
  }
  std::string name(reinterpret_cast<const char*>(raw_name), 8U);
  const auto space = name.find(' ');
  return space == std::string::npos ? name : name.substr(0U, space);
}

// Reads one packed table (AI2048Q2 format): four 2^24-entry 4x6 patterns, each split into
// blocks of 16 float32-quantized int8 values with one float32 scale per block.
template <typename ReadExact>
bool LoadPackedTables(ReadExact&& read_exact, std::string* error) {
  std::array<std::uint8_t, 8> magic{};
  if (!read_exact(magic.data(), magic.size())) {
    SetError(error, "packed TDL weights are truncated at the header");
    return false;
  }
  if (std::memcmp(magic.data(), "AI2048Q2", magic.size()) != 0) {
    SetError(error, "packed TDL weights have an unknown format");
    return false;
  }
  std::array<std::uint8_t, 4> count_bytes{};
  if (!read_exact(count_bytes.data(), count_bytes.size())) {
    SetError(error, "packed TDL weights are truncated before the table count");
    return false;
  }
  constexpr std::uint32_t kTableCount = 4U;
  constexpr std::uint32_t kBlockSize = 16U;
  constexpr std::uint64_t kTableLength = 1ULL << 24U;
  const std::uint32_t table_count = ReadLittleEndian32(count_bytes.data());
  if (table_count != kTableCount) {
    SetError(error, "packed TDL weights must contain four 4x6 patterns");
    return false;
  }
  if (!moporgic::weight::wghts().empty()) {
    SetError(error, "TDL2048+ weights have already been loaded");
    return false;
  }

  std::vector<std::string> created_signs;
  bool committed = false;
  const auto cleanup = [&]() {
    if (committed) {
      return;
    }
    for (const std::string& sign : created_signs) {
      moporgic::weight::erase(sign);
    }
  };

  for (std::uint32_t table = 0U; table < table_count; ++table) {
    std::array<std::uint8_t, 8> raw_name{};
    if (!read_exact(raw_name.data(), raw_name.size())) {
      SetError(error, "packed TDL weights are truncated in a table header");
      cleanup();
      return false;
    }
    std::array<std::uint8_t, 12> table_header{};
    if (!read_exact(table_header.data(), table_header.size())) {
      SetError(error, "packed TDL weights are truncated in a table header");
      cleanup();
      return false;
    }
    const std::uint32_t length = ReadLittleEndian32(table_header.data());
    const std::uint32_t block_size = ReadLittleEndian32(table_header.data() + 4U);
    const std::uint32_t scale_count = ReadLittleEndian32(table_header.data() + 8U);
    if (length != kTableLength || block_size != kBlockSize || scale_count != length / block_size) {
      SetError(error, "packed TDL weight table has an unexpected shape");
      cleanup();
      return false;
    }
    std::vector<float> scales(scale_count);
    if (!read_exact(scales.data(), scales.size() * sizeof(float))) {
      SetError(error, "packed TDL weights are truncated in the scale table");
      cleanup();
      return false;
    }

    const std::string sign = DecodePackedWeightSign(raw_name.data(), length);
    auto& weight = moporgic::weight::make(sign, length);
    created_signs.push_back(sign);
    auto* values = weight.data<moporgic::weight::structure>();
    constexpr std::size_t kChunk = 1U << 20U;
    std::vector<std::uint8_t> quantized(kChunk);
    std::uint32_t index = 0U;
    while (index < length) {
      const std::uint32_t chunk =
          std::min<std::uint32_t>(static_cast<std::uint32_t>(kChunk), length - index);
      if (!read_exact(quantized.data(), chunk)) {
        SetError(error, "packed TDL weights are truncated in a value table");
        cleanup();
        return false;
      }
      for (std::uint32_t offset = 0U; offset < chunk; ++offset) {
        const std::uint32_t position = index + offset;
        const auto quantized_value = static_cast<std::int8_t>(quantized[offset]);
        values[position].value =
            static_cast<float>(quantized_value) * scales[position / block_size];
      }
      index += chunk;
    }
  }

  moporgic::utils::options::option make;
  make += "4x6patt";
  moporgic::utils::make_network(make);
  if (moporgic::feature::feats().empty()) {
    SetError(error, "packed TDL weights constructed no 4x6patt features");
    cleanup();
    return false;
  }
  committed = true;
  return true;
}

#if defined(__ANDROID__)
[[nodiscard]] bool LoadPackedAssetLocked(std::string* error) {
  if (g_android_asset_manager == nullptr) {
    SetError(error, "Android asset manager is not available for TDL weights");
    return false;
  }
  AAsset* asset =
      AAssetManager_open(g_android_asset_manager, kAndroidWeightsAsset, AASSET_MODE_STREAMING);
  if (asset == nullptr) {
    SetError(error, std::string("Android TDL weights asset is missing: ") + kAndroidWeightsAsset);
    return false;
  }
  const auto read_exact = [asset](void* destination, std::size_t size) {
    auto* bytes = static_cast<std::uint8_t*>(destination);
    std::size_t remaining = size;
    while (remaining > 0U) {
      const int request =
          static_cast<int>(std::min<std::size_t>(remaining, std::numeric_limits<int>::max()));
      const int result = AAsset_read(asset, bytes, request);
      if (result <= 0) {
        return false;
      }
      bytes += result;
      remaining -= static_cast<std::size_t>(result);
    }
    return true;
  };
  const bool loaded = LoadPackedTables(read_exact, error);
  AAsset_close(asset);
  return loaded;
}
#endif

}  // namespace

bool LoadWeights(const std::string& path, std::string* error) {
  const std::lock_guard<std::mutex> lock(g_mutex);
  if (g_loaded) {
    if (path == g_loaded_path) {
      return true;
    }
    SetError(error, "TDL2048+ weights are already loaded from a different path");
    return false;
  }
  {
    std::ifstream probe(path, std::ios::binary);
    std::array<char, 8> magic{};
    probe.read(magic.data(), static_cast<std::streamsize>(magic.size()));
    if (probe.gcount() == static_cast<std::streamsize>(magic.size()) &&
        std::memcmp(magic.data(), "AI2048Q2", magic.size()) == 0) {
      std::ifstream packed(path, std::ios::binary);
      if (!packed) {
        SetError(error, "could not open packed TDL weights: " + path);
        return false;
      }
      const auto read_exact = [&packed](void* destination, std::size_t size) {
        packed.read(static_cast<char*>(destination), static_cast<std::streamsize>(size));
        return packed.gcount() == static_cast<std::streamsize>(size);
      };
      if (!LoadPackedTables(read_exact, error)) {
        return false;
      }
      g_loaded = true;
      g_loaded_path = path;
      return true;
    }
  }
  try {
    moporgic::utils::options::option load;
    load += path;
    moporgic::utils::load_network(load);
    if (moporgic::weight::wghts().empty()) {
      SetError(error, "TDL2048+ loaded no weight tables from: " + path);
      return false;
    }
    moporgic::utils::options::option make;
    make += "4x6patt";
    moporgic::utils::make_network(make);
    if (moporgic::feature::feats().empty()) {
      SetError(error, "TDL2048+ constructed no 4x6patt features from the loaded weights");
      return false;
    }
    g_loaded = true;
    g_loaded_path = path;
    return true;
  } catch (const std::exception& exception) {
    SetError(error, std::string("TDL2048+ weight load failed: ") + exception.what());
    return false;
  } catch (...) {
    SetError(error, "TDL2048+ weight load failed with an unknown exception");
    return false;
  }
}

bool IsLoaded() noexcept {
  const std::lock_guard<std::mutex> lock(g_mutex);
  return g_loaded;
}

#if defined(__ANDROID__)
void SetAndroidAssetManager(void* asset_manager) {
  const std::lock_guard<std::mutex> lock(g_mutex);
  g_android_asset_manager = static_cast<AAssetManager*>(asset_manager);
}

bool LoadAndroidAssetWeights(std::string* error) {
  const std::lock_guard<std::mutex> lock(g_mutex);
  if (g_loaded) {
    return true;
  }
  if (!LoadPackedAssetLocked(error)) {
    return false;
  }
  g_loaded = true;
  g_loaded_path = kAndroidWeightsAsset;
  return true;
}
#endif

std::optional<int> PickMove(const core::Board& exponents, int depth_ply, std::string* error) {
  const std::lock_guard<std::mutex> lock(g_mutex);
  if (!g_loaded) {
    SetError(error, "TDL2048+ weights have not been loaded");
    return std::nullopt;
  }
  if (depth_ply < 1 || depth_ply > 12) {
    SetError(error, "TDL2048+ depth must be in [1, 12]");
    return std::nullopt;
  }
  try {
    // Upstream always keeps at least a one-block transposition cache. Clearing it per request
    // makes a hint request unable to perturb a later move choice (and keeps same-position calls
    // deterministic); the default cache is a single block, so this is effectively free.
    moporgic::cache::refresh();
    moporgic::board board;
    for (std::size_t index = 0; index < exponents.size(); ++index) {
      board.at5(static_cast<u32>(index), static_cast<u32>(exponents[index]));
    }
    // TDL's expectimax uses the 64-bit (4-bit exponent) representation. For tiles above 32768
    // downgrade tile ranks with upstream's own shift80(), then search the equivalent board.
    // The chosen direction is invariant under this monotone rank shift.
    moporgic::board search_board = board;
    int downgrades = 0;
    while ((search_board.scale80() & ~0xFFFFu) != 0 && downgrades < 32) {
      search_board.shift80(1);
      ++downgrades;
    }
    if ((search_board.scale80() & ~0xFFFFu) != 0) {
      SetError(error, "TDL2048+ could not downgrade high tiles for search");
      return std::nullopt;
    }
    moporgic::utils::options::option options;
    options["make"] = "4x6patt";
    options["spec"] = "4x6patt";
    options["search"] = std::to_string(depth_ply) + "p";
    moporgic::method method = moporgic::method::parse(options);
    moporgic::select best;
    best(search_board, moporgic::feature::feats(), method);
    if (!best) {
      SetError(error, "TDL2048+ found no legal move");
      return std::nullopt;
    }
    return static_cast<int>(best.opcode());
  } catch (const std::exception& exception) {
    SetError(error, std::string("TDL2048+ move search failed: ") + exception.what());
    return std::nullopt;
  } catch (...) {
    SetError(error, "TDL2048+ move search failed with an unknown exception");
    return std::nullopt;
  }
}

std::optional<std::array<double, 4>> MoveValues(const core::Board& exponents, int depth_ply,
                                                std::string* error) {
  const std::lock_guard<std::mutex> lock(g_mutex);
  if (!g_loaded) {
    SetError(error, "TDL2048+ weights have not been loaded");
    return std::nullopt;
  }
  if (depth_ply < 1 || depth_ply > 12) {
    SetError(error, "TDL2048+ depth must be in [1, 12]");
    return std::nullopt;
  }
  try {
    moporgic::cache::refresh();
    moporgic::board board;
    for (std::size_t index = 0; index < exponents.size(); ++index) {
      board.at5(static_cast<u32>(index), static_cast<u32>(exponents[index]));
    }
    moporgic::board search_board = board;
    int downgrades = 0;
    while ((search_board.scale80() & ~0xFFFFu) != 0 && downgrades < 32) {
      search_board.shift80(1);
      ++downgrades;
    }
    if ((search_board.scale80() & ~0xFFFFu) != 0) {
      SetError(error, "TDL2048+ could not downgrade high tiles for move values");
      return std::nullopt;
    }
    moporgic::utils::options::option options;
    options["make"] = "4x6patt";
    options["spec"] = "4x6patt";
    options["search"] = std::to_string(depth_ply) + "p";
    moporgic::method method = moporgic::method::parse(options);
    moporgic::select best;
    best(search_board, moporgic::feature::feats(), method);
    if (!best) {
      SetError(error, "TDL2048+ found no legal move");
      return std::nullopt;
    }
    std::array<double, 4> values{};
    for (std::size_t index = 0; index < values.size(); ++index) {
      values[index] = static_cast<double>(best.move[index].esti);
    }
    return values;
  } catch (const std::exception& exception) {
    SetError(error, std::string("TDL2048+ move value search failed: ") + exception.what());
    return std::nullopt;
  } catch (...) {
    SetError(error, "TDL2048+ move value search failed with an unknown exception");
    return std::nullopt;
  }
}

std::optional<core::Board> ApplyUpstreamOpcode(const core::Board& exponents, int opcode,
                                               std::string* error) {
  if (opcode < 0 || opcode > 3) {
    SetError(error, "TDL2048+ opcode must be in [0, 3]");
    return std::nullopt;
  }
  try {
    moporgic::board board;
    for (std::size_t index = 0; index < exponents.size(); ++index) {
      board.at5(static_cast<u32>(index), static_cast<u32>(exponents[index]));
    }
    if (board.move80(static_cast<u32>(opcode)) < 0) {
      return std::nullopt;
    }
    core::Board result{};
    for (std::size_t index = 0; index < result.size(); ++index) {
      result[index] = static_cast<std::uint8_t>(board.at5(static_cast<u32>(index)));
    }
    return result;
  } catch (const std::exception& exception) {
    SetError(error, std::string("TDL2048+ opcode apply failed: ") + exception.what());
    return std::nullopt;
  } catch (...) {
    SetError(error, "TDL2048+ opcode apply failed with an unknown exception");
    return std::nullopt;
  }
}

}  // namespace ai2048::ai::tdl_bridge
