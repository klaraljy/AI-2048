#ifndef AI2048_AI_TDL_ADAPTIVE_ADVISOR_H_
#define AI2048_AI_TDL_ADAPTIVE_ADVISOR_H_

#include <optional>
#include <string>

#include "ai/move_advisor.h"
#include "core/board.h"

namespace ai2048::ai {

struct TdlAdaptiveConfig {
  int base_depth;
  int late_depth;
  int empty_threshold;
};

// Hard-mode experiment: fixed deterministic depth schedule driven by the current empty-cell
// count (late_depth when empty_cells <= empty_threshold, otherwise base_depth). No wall clock
// affects the choice.
class TdlAdaptiveAdvisor final : public MoveAdvisor {
 public:
  [[nodiscard]] static std::optional<TdlAdaptiveAdvisor> Create(const std::string& weight_path,
                                                                int base_depth, int late_depth,
                                                                int empty_threshold,
                                                                std::string* error);

  [[nodiscard]] std::optional<core::Direction> Suggest(const core::Board& board) override;

 private:
  explicit TdlAdaptiveAdvisor(TdlAdaptiveConfig config) noexcept : config_(config) {}

  [[maybe_unused]] TdlAdaptiveConfig config_;
};

}  // namespace ai2048::ai

#endif  // AI2048_AI_TDL_ADAPTIVE_ADVISOR_H_
