#include "ai/hard_hybrid_advisor.h"

#include <algorithm>
#include <array>
#include <limits>
#include <utility>
#include <vector>

#include "core/rules.h"

#if !defined(__ANDROID__)
#include "ai/tdl2048_bridge.h"
#endif

namespace ai2048::ai {
namespace {

[[maybe_unused]] constexpr std::array<core::Direction, 4> kDirections = {
    core::Direction::kUp,
    core::Direction::kRight,
    core::Direction::kDown,
    core::Direction::kLeft,
};
constexpr int kMinTopK = 1;
constexpr int kMaxTopK = 4;

}  // namespace

std::optional<HardHybridAdvisor> HardHybridAdvisor::Create(core::RulesetId ruleset,
                                                           const std::string& weight_path,
                                                           HardHybridConfig config,
                                                           std::string* error) {
  if (config.top_k < kMinTopK || config.top_k > kMaxTopK) {
    if (error != nullptr) {
      *error = "HardHybridAdvisor top_k must be in [1, 4]";
    }
    return std::nullopt;
  }
  if (ruleset != core::RulesetId::kHardMixV1) {
    if (error != nullptr) {
      *error = "HardHybridAdvisor is for hard-mix-v1 only";
    }
    return std::nullopt;
  }
#if defined(__ANDROID__)
  (void)weight_path;
  if (error != nullptr) {
    *error = "HardHybridAdvisor requires TDL2048+ weights (not packaged on Android)";
  }
  return std::nullopt;
#else
  if (!tdl_bridge::LoadWeights(weight_path, error)) {
    return std::nullopt;
  }
  auto policy = PolicyExpectimaxAdvisor::Create(ruleset, config.policy_depth, error);
  if (!policy.has_value()) {
    return std::nullopt;
  }
  return HardHybridAdvisor(std::make_unique<PolicyExpectimaxAdvisor>(std::move(policy).value()),
                           config);
#endif
}

std::optional<core::Direction> HardHybridAdvisor::Suggest(const core::Board& board) {
#if defined(__ANDROID__)
  (void)board;
  return std::nullopt;
#else
  std::string error;
  const auto values = tdl_bridge::MoveValues(board, config_.tdl_depth, &error);
  if (!values.has_value()) {
    return std::nullopt;
  }
  std::vector<std::pair<double, core::Direction>> candidates;
  candidates.reserve(values->size());
  for (std::size_t index = 0; index < kDirections.size(); ++index) {
    if (core::Move(board, kDirections[index]).moved) {
      candidates.emplace_back((*values)[index], kDirections[index]);
    }
  }
  std::stable_sort(candidates.begin(), candidates.end(),
                   [](const auto& left, const auto& right) { return left.first > right.first; });
  const std::size_t candidate_count =
      std::min(candidates.size(), static_cast<std::size_t>(config_.top_k));
  double best_value = std::numeric_limits<double>::lowest();
  std::optional<core::Direction> best_direction;
  for (std::size_t index = 0; index < candidate_count; ++index) {
    const auto value = policy_->EvaluateMove(board, candidates[index].second);
    if (value.has_value() && (!best_direction.has_value() || value.value() > best_value)) {
      best_value = value.value();
      best_direction = candidates[index].second;
    }
  }
  return best_direction;
#endif
}

}  // namespace ai2048::ai
