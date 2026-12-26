#include "core/ruleset.h"

namespace ai2048::core {

std::string_view RulesetName(RulesetId ruleset) noexcept {
  switch (ruleset) {
    case RulesetId::kStdV1:
      return "std-v1";
    case RulesetId::kEasyV1:
      return "easy-v1";
    case RulesetId::kHardMixV1:
      return "hard-mix-v1";
    case RulesetId::kHellV1:
      return "hell-v1";
  }
  return "unknown";
}

std::optional<RulesetId> ParseRuleset(std::string_view name) noexcept {
  for (const RulesetId ruleset : kAllRulesets) {
    if (RulesetName(ruleset) == name) {
      return ruleset;
    }
  }
  return std::nullopt;
}

bool IsStochasticRuleset(RulesetId ruleset) noexcept { return ruleset != RulesetId::kHellV1; }

}  // namespace ai2048::core
