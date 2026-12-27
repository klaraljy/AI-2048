#include "ai/hell_exact_advisor.h"

#include <gtest/gtest.h>

#include <string>

#include "ai/adversarial_spawner.h"
#include "core/game.h"
#include "core/rules.h"

namespace ai2048::ai {

TEST(HellExactAdvisorTest, RejectsUnsupportedDepth) {
  std::string error;
  EXPECT_FALSE(HellExactAdvisor::Create(0, &error).has_value());
  EXPECT_FALSE(error.empty());
  EXPECT_TRUE(HellExactAdvisor::Create(6, nullptr).has_value());
  EXPECT_FALSE(HellExactAdvisor::Create(8, nullptr).has_value());
}

TEST(HellExactAdvisorTest, SuggestsLegalDeterministicMoves) {
  auto first = HellExactAdvisor::Create(2, nullptr);
  auto second = HellExactAdvisor::Create(2, nullptr);
  ASSERT_TRUE(first.has_value());
  ASSERT_TRUE(second.has_value());
  AdversarialSpawner spawner;
  auto game = core::Game::New(core::RulesetId::kHellV1, 31415U, &spawner);
  ASSERT_TRUE(game.has_value());
  for (int step = 0; step < 12; ++step) {
    const core::GameSnapshot snapshot = game->Snapshot();
    if (snapshot.game_over) {
      break;
    }
    const auto a = first->Suggest(snapshot.board);
    const auto b = second->Suggest(snapshot.board);
    ASSERT_TRUE(a.has_value());
    ASSERT_EQ(a, b);
    ASSERT_TRUE(core::Move(snapshot.board, a.value()).moved);
    ASSERT_TRUE(game->ApplyMove(a.value()).move.moved);
  }
}

}  // namespace ai2048::ai
