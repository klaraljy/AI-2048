#ifndef AI2048_AI_TDL2048_ADVISOR_H_
#define AI2048_AI_TDL2048_ADVISOR_H_

#include <optional>
#include <string>

#include "ai/move_advisor.h"
#include "core/board.h"

namespace ai2048::ai {

// First standard-rules advisor: upstream TDL2048+ 4x6patt expectimax, validated by core.
class Tdl2048Advisor final : public MoveAdvisor {
 public:
  [[nodiscard]] static std::optional<Tdl2048Advisor> Create(const std::string& weight_path,
                                                            int depth_ply, std::string* error);

  [[nodiscard]] std::optional<core::Direction> Suggest(const core::Board& board) override;
  [[nodiscard]] int depth_ply() const noexcept { return depth_ply_; }

 private:
  explicit Tdl2048Advisor(int depth_ply) noexcept : depth_ply_(depth_ply) {}

  int depth_ply_;
};

}  // namespace ai2048::ai

#endif  // AI2048_AI_TDL2048_ADVISOR_H_
