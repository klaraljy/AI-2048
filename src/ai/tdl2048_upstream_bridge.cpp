// Isolated bridge to the unmodified TDL2048+ monolith (MIT).
// This translation unit intentionally includes the upstream .cpp (with main renamed), so it
// is compiled with warnings disabled; evaluation/validation lives in src/core and tests.
#include <mutex>
#include <string>

#include "ai/tdl2048_bridge.h"

#define main ai2048_tdl2048_renamed_main
#include "../../third_party/tdl2048/2048.cpp"
#undef main

namespace ai2048::ai::tdl_bridge {
namespace {

std::mutex g_mutex;
bool g_loaded = false;
std::string g_loaded_path;

void SetError(std::string* error, const std::string& message) {
  if (error != nullptr) {
    *error = message;
  }
}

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
