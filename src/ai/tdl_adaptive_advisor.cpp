#include "ai/tdl_adaptive_advisor.h"

#include <optional>

#include "core/rules.h"

#if !defined(__ANDROID__)
#include "ai/tdl2048_bridge.h"
#endif

namespace ai2048::ai {
namespace {

constexpr int kMinDepthPly = 1;
constexpr int kMaxDepthPly = 12;
constexpr int kMaxBoardCells = core::kCellCount;

#if !defined(__ANDROID__)
[[nodiscard]] std::optional<core::Direction> FromUpstreamOpcode(int opcode) noexcept {
  switch (opcode) {
    case 0:
      return core::Direction::kUp;
    case 1:
      return core::Direction::kRight;
    case 2:
      return core::Direction::kDown;
    case 3:
      return core::Direction::kLeft;
    default:
      return std::nullopt;
  }
}
#endif

}  // namespace

std::optional<TdlAdaptiveAdvisor> TdlAdaptiveAdvisor::Create(const std::string& weight_path,
                                                             int base_depth, int late_depth,
                                                             int empty_threshold,
                                                             std::string* error) {
  if (base_depth < kMinDepthPly || base_depth > kMaxDepthPly || late_depth < kMinDepthPly ||
      late_depth > kMaxDepthPly || empty_threshold < 0 || empty_threshold > kMaxBoardCells) {
    if (error != nullptr) {
      *error = "TDL adaptive options require depth in [1, 12] and empty_threshold in [0, 16]";
    }
    return std::nullopt;
  }
#if defined(__ANDROID__)
  (void)weight_path;
  (void)empty_threshold;
  if (error != nullptr) {
    *error = "TDL2048+ is unavailable on Android (weights are not packaged in the APK)";
  }
  return std::nullopt;
#else
  if (!tdl_bridge::LoadWeights(weight_path, error)) {
    return std::nullopt;
  }
  return TdlAdaptiveAdvisor({base_depth, late_depth, empty_threshold});
#endif
}

std::optional<core::Direction> TdlAdaptiveAdvisor::Suggest(const core::Board& board) {
#if defined(__ANDROID__)
  (void)board;
  return std::nullopt;
#else
  const int depth = core::CountEmptyCells(board) <= config_.empty_threshold ? config_.late_depth
                                                                            : config_.base_depth;
  std::string error;
  const auto opcode = tdl_bridge::PickMove(board, depth, &error);
  if (!opcode.has_value()) {
    return std::nullopt;
  }
  const auto direction = FromUpstreamOpcode(opcode.value());
  if (!direction.has_value() || !core::Move(board, direction.value()).moved) {
    return std::nullopt;
  }
  return direction;
#endif
}

}  // namespace ai2048::ai
