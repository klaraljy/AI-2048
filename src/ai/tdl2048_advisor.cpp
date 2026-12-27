#include "ai/tdl2048_advisor.h"

#include "core/rules.h"

#if !defined(__ANDROID__)
#include "ai/tdl2048_bridge.h"
#endif

namespace ai2048::ai {
namespace {

constexpr int kMinDepthPly = 1;
constexpr int kMaxDepthPly = 12;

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

std::optional<Tdl2048Advisor> Tdl2048Advisor::Create(const std::string& weight_path, int depth_ply,
                                                     std::string* error) {
  if (depth_ply < kMinDepthPly || depth_ply > kMaxDepthPly) {
    if (error != nullptr) {
      *error = "TDL2048+ depth must be in [1, 12]";
    }
    return std::nullopt;
  }
#if defined(__ANDROID__)
  (void)weight_path;
  if (error != nullptr) {
    *error = "TDL2048+ is unavailable on Android (weights are not packaged in the APK)";
  }
  return std::nullopt;
#else
  if (!tdl_bridge::LoadWeights(weight_path, error)) {
    return std::nullopt;
  }
  return Tdl2048Advisor(depth_ply);
#endif
}

std::optional<core::Direction> Tdl2048Advisor::Suggest(const core::Board& board) {
#if defined(__ANDROID__)
  (void)board;
  return std::nullopt;
#else
  std::string error;
  const auto opcode = tdl_bridge::PickMove(board, depth_ply_, &error);
  if (!opcode.has_value()) {
    return std::nullopt;
  }
  const auto direction = FromUpstreamOpcode(opcode.value());
  if (!direction.has_value()) {
    return std::nullopt;
  }
  // The core is the only rules source: reject any upstream answer that is not a legal move.
  if (!core::Move(board, direction.value()).moved) {
    return std::nullopt;
  }
  return direction;
#endif
}

}  // namespace ai2048::ai
