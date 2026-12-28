#ifndef AI2048_AI_TDL2048_BRIDGE_H_
#define AI2048_AI_TDL2048_BRIDGE_H_

#include <array>
#include <cstdint>
#include <optional>
#include <string>

#include "core/board.h"

namespace ai2048::ai::tdl_bridge {

// Loads the upstream 4x6patt weight file and builds the matching feature tables.
// TDL2048+ keeps its network in process-global state, so this is deliberately a singleton.
[[nodiscard]] bool LoadWeights(const std::string& path, std::string* error);
[[nodiscard]] bool IsLoaded() noexcept;

#if defined(__ANDROID__)
// The Android APK ships a packed, block-quantized 4x6patt weight asset instead of the
// 805 MB training file. The asset manager is supplied once by the JNI shell; the first AI
// request loads and dequantizes the tables lazily on the native worker thread.
void SetAndroidAssetManager(void* asset_manager);
[[nodiscard]] bool LoadAndroidAssetWeights(std::string* error);
#endif

// exponents are core board exponents (row-major, 1 = tile 2, 2 = tile 4, ...).
// Returns the upstream opcode: 0=up, 1=right, 2=down, 3=left; nullopt for no legal move/error.
// depth_ply is the TDL search depth (1 means its one-step evaluation; use 2 or 4 for search).
[[nodiscard]] std::optional<int> PickMove(const core::Board& exponents, int depth_ply,
                                          std::string* error);

// Raw upstream state values for opcodes 0..3 (up/right/down/left); invalid moves are
// very negative. Used by experimental hard candidate re-ranking without changing the search.
[[nodiscard]] std::optional<std::array<double, 4>> MoveValues(const core::Board& exponents,
                                                              int depth_ply, std::string* error);

// Applies an upstream opcode (0=up, 1=right, 2=down, 3=left) to a core board and converts the
// result back. Used by tests to verify the core<->upstream direction/board mapping.
[[nodiscard]] std::optional<core::Board> ApplyUpstreamOpcode(const core::Board& exponents,
                                                             int opcode, std::string* error);

}  // namespace ai2048::ai::tdl_bridge

#endif  // AI2048_AI_TDL2048_BRIDGE_H_
