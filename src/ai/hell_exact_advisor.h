#ifndef AI2048_AI_HELL_EXACT_ADVISOR_H_
#define AI2048_AI_HELL_EXACT_ADVISOR_H_

#include <optional>
#include <string>

#include "ai/move_advisor.h"
#include "core/board.h"

namespace ai2048::ai {

// Plans against the real deterministic hell spawner: after each candidate player move it asks the
// unchanged AdversarialSpawner for the one tile that will actually be placed, then continues the
// deterministic line. This is an alternative AI search algorithm, not a change to hell generation.
class HellExactAdvisor final : public MoveAdvisor {
 public:
  [[nodiscard]] static std::optional<HellExactAdvisor> Create(int depth_ply, std::string* error);

  [[nodiscard]] std::optional<core::Direction> Suggest(const core::Board& board) override;
  [[nodiscard]] int depth_ply() const noexcept { return depth_ply_; }

 private:
  explicit HellExactAdvisor(int depth_ply) noexcept : depth_ply_(depth_ply) {}

  int depth_ply_;
};

}  // namespace ai2048::ai

#endif  // AI2048_AI_HELL_EXACT_ADVISOR_H_
