#ifndef AI2048_CORE_RULESET_H_
#define AI2048_CORE_RULESET_H_

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

namespace ai2048::core {

enum class RulesetId : std::uint8_t {
  kStdV1 = 0,
  kEasyV1 = 1,
  kHardMixV1 = 2,
  kHellV1 = 3,
};

inline constexpr std::array<RulesetId, 4> kAllRulesets = {
    RulesetId::kStdV1,
    RulesetId::kEasyV1,
    RulesetId::kHardMixV1,
    RulesetId::kHellV1,
};

[[nodiscard]] std::string_view RulesetName(RulesetId ruleset) noexcept;
[[nodiscard]] std::optional<RulesetId> ParseRuleset(std::string_view name) noexcept;
[[nodiscard]] bool IsStochasticRuleset(RulesetId ruleset) noexcept;

}  // namespace ai2048::core

#endif  // AI2048_CORE_RULESET_H_
