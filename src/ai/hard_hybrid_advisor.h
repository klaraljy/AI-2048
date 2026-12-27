#ifndef AI2048_AI_HARD_HYBRID_ADVISOR_H_
#define AI2048_AI_HARD_HYBRID_ADVISOR_H_

#include <memory>
#include <optional>
#include <string>

#include "ai/move_advisor.h"
#include "ai/policy_expectimax_advisor.h"
#include "core/board.h"
#include "core/ruleset.h"

namespace ai2048::ai {

struct HardHybridConfig {
  int tdl_depth;
  int policy_depth;
  int top_k;
};

// Uses TDL's pretrained pattern search only to propose the top K legal directions, then
// re-ranks those directions with the first-party PolicyExpectimax using the real hard chance
// weights. This is a deterministic proposal/re-rank experiment; it does not alter spawning.
class HardHybridAdvisor final : public MoveAdvisor {
 public:
  [[nodiscard]] static std::optional<HardHybridAdvisor> Create(core::RulesetId ruleset,
                                                               const std::string& weight_path,
                                                               HardHybridConfig config,
                                                               std::string* error);

  [[nodiscard]] std::optional<core::Direction> Suggest(const core::Board& board) override;

 private:
  HardHybridAdvisor(std::unique_ptr<PolicyExpectimaxAdvisor> policy,
                    HardHybridConfig config) noexcept
      : policy_(std::move(policy)), config_(config) {}

  std::unique_ptr<PolicyExpectimaxAdvisor> policy_;
  [[maybe_unused]] HardHybridConfig config_;
};

}  // namespace ai2048::ai

#endif  // AI2048_AI_HARD_HYBRID_ADVISOR_H_
