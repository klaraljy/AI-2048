#ifndef AI2048_AI_POLICY_EXPECTIMAX_ADVISOR_H_
#define AI2048_AI_POLICY_EXPECTIMAX_ADVISOR_H_

#include <optional>
#include <string>

#include "ai/move_advisor.h"
#include "core/board.h"
#include "core/ruleset.h"

namespace ai2048::ai {

// First-party chance-aware advisor for the stochastic rulesets. Every chance node enumerates
// core::ComputeSpawnWeights for the active ruleset; it never assumes TDL's standard 0.9/0.1
// distribution. Depth is the number of player moves looked ahead (1..3).
class PolicyExpectimaxAdvisor final : public MoveAdvisor {
 public:
  [[nodiscard]] static std::optional<PolicyExpectimaxAdvisor> Create(core::RulesetId ruleset,
                                                                     int depth_ply,
                                                                     std::string* error);

  [[nodiscard]] std::optional<core::Direction> Suggest(const core::Board& board) override;
  [[nodiscard]] std::optional<double> EvaluateMove(const core::Board& board,
                                                   core::Direction direction) const;
  [[nodiscard]] core::RulesetId ruleset() const noexcept { return ruleset_; }
  [[nodiscard]] int depth_ply() const noexcept { return depth_ply_; }

 private:
  PolicyExpectimaxAdvisor(core::RulesetId ruleset, int depth_ply) noexcept
      : ruleset_(ruleset), depth_ply_(depth_ply) {}

  core::RulesetId ruleset_;
  int depth_ply_;
};

}  // namespace ai2048::ai

#endif  // AI2048_AI_POLICY_EXPECTIMAX_ADVISOR_H_
