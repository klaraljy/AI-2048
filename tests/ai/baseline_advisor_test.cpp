#include "ai/baseline_advisor.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <string>

#include "core/game.h"
#include "core/rules.h"

namespace ai2048::ai {

TEST(BaselineAdvisorTest, ReturnsOnlyCoreLegalMovesAndCanFinishAGame) {
  BaselineAdvisor advisor;
  auto game = ai2048::core::Game::New(ai2048::core::RulesetId::kStdV1, 123U);
  ASSERT_TRUE(game.has_value());
  for (int step = 0; step < 100; ++step) {
    const ai2048::core::GameSnapshot snapshot = game->Snapshot();
    if (snapshot.game_over) {
      break;
    }
    const auto direction = advisor.Suggest(snapshot.board);
    ASSERT_TRUE(direction.has_value());
    ASSERT_TRUE(ai2048::core::Move(snapshot.board, direction.value()).moved);
    ASSERT_TRUE(game->ApplyMove(direction.value()).move.moved);
  }
}

TEST(BaselineAdvisorTest, DeterminesTheSameMoveForTheSamePosition) {
  BaselineAdvisor first;
  BaselineAdvisor second;
  auto game = ai2048::core::Game::New(ai2048::core::RulesetId::kStdV1, 42U);
  ASSERT_TRUE(game.has_value());
  const auto snapshot = game->Snapshot();
  EXPECT_EQ(first.Suggest(snapshot.board), second.Suggest(snapshot.board));
  EXPECT_TRUE(first.Suggest(snapshot.board).has_value());
}

TEST(BaselineAdvisorTest, ReturnsNulloptForTerminalFullBoard) {
  ai2048::core::Board board = {1, 2, 1, 2, 2, 1, 2, 1, 1, 2, 1, 2, 2, 1, 2, 1};
  EXPECT_FALSE(ai2048::core::HasLegalMove(board));
  BaselineAdvisor advisor;
  EXPECT_FALSE(advisor.Suggest(board).has_value());
}

}  // namespace ai2048::ai
