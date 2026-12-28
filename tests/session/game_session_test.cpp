#include "session/game_session.h"

#include <gtest/gtest.h>

#include <array>
#include <string>

#include "protocol/protocol.h"

namespace ai2048::session {
namespace {

[[nodiscard]] protocol::Request MakeRequest(std::uint64_t id, const std::string& op,
                                            const std::string& payload = "{}") {
  const std::string text =
      "{\"id\":" + std::to_string(id) + ",\"op\":\"" + op + "\",\"payload\":" + payload + "}";
  std::string error;
  auto request = protocol::ParseRequest(text, &error);
  EXPECT_TRUE(request.has_value()) << error;
  return request.value();
}

TEST(GameSessionTest, HandlesNewGameMoveAndUndoThroughProtocol) {
  GameSession session("");
  const std::string created =
      session.HandleBlocking(MakeRequest(1, "new_game", R"({"difficulty":"normal","seed":"7"})"));
  EXPECT_NE(created.find(R"("ok":true)"), std::string::npos);
  EXPECT_NE(created.find(R"("ruleset":"std-v1")"), std::string::npos);
  EXPECT_NE(created.find(R"("can_undo":false)"), std::string::npos);
  bool moved = false;
  for (const char* direction : {"up", "down", "left", "right"}) {
    const std::string response = session.HandleBlocking(
        MakeRequest(2, "move", std::string("{\"direction\":\"") + direction + "\"}"));
    if (response.find(R"("moved":true)") != std::string::npos) {
      moved = true;
      EXPECT_NE(response.find(R"("can_undo":true)"), std::string::npos);
      EXPECT_NE(response.find(R"("step":{"moved":true)"), std::string::npos);
      EXPECT_NE(response.find(R"("spawned":true)"), std::string::npos);
      EXPECT_NE(response.find(R"("moves":[{"fromRow":)"), std::string::npos);
      EXPECT_NE(response.find(R"("gained":)"), std::string::npos);
      break;
    }
  }
  ASSERT_TRUE(moved);
  const std::string undone = session.HandleBlocking(MakeRequest(3, "undo"));
  EXPECT_NE(undone.find(R"("undone":true)"), std::string::npos);
  EXPECT_NE(undone.find(R"("can_undo":false)"), std::string::npos);
  const std::string bad =
      session.HandleBlocking(MakeRequest(4, "new_game", R"({"difficulty":"impossible"})"));
  EXPECT_NE(bad.find("bad_difficulty"), std::string::npos);
}

TEST(GameSessionTest, BlockingAiHandlesEveryRulesetWithTheCorrectAdvisor) {
  GameSession session("");
  const std::string easy =
      session.HandleBlocking(MakeRequest(1, "new_game", R"({"difficulty":"easy","seed":"11"})"));
  ASSERT_NE(easy.find(R"("ok":true)"), std::string::npos);
  const std::string easy_ai = session.HandleBlocking(MakeRequest(2, "ai_move"));
  EXPECT_NE(easy_ai.find(R"("ok":true)"), std::string::npos);
  EXPECT_NE(easy_ai.find("policy-expectimax-1"), std::string::npos);

  const std::string hell =
      session.HandleBlocking(MakeRequest(3, "new_game", R"({"difficulty":"hell","seed":"42"})"));
  ASSERT_NE(hell.find(R"("ok":true)"), std::string::npos);
  const std::string hell_ai = session.HandleBlocking(MakeRequest(4, "ai_move"));
  EXPECT_NE(hell_ai.find(R"("ok":true)"), std::string::npos);
  EXPECT_NE(hell_ai.find("adversarial-minimax-1"), std::string::npos);

  const std::string standard =
      session.HandleBlocking(MakeRequest(5, "new_game", R"({"difficulty":"normal","seed":"7"})"));
  ASSERT_NE(standard.find(R"("ok":true)"), std::string::npos);
  const std::string standard_ai =
      session.HandleBlocking(MakeRequest(6, "ai_move", R"({"strength":"standard"})"));
  EXPECT_NE(standard_ai.find(R"("ok":true)"), std::string::npos);
  EXPECT_NE(standard_ai.find("policy-expectimax-2"), std::string::npos);
  const std::string beginner_ai =
      session.HandleBlocking(MakeRequest(7, "ai_move", R"({"strength":"beginner"})"));
  EXPECT_NE(beginner_ai.find(R"("ok":true)"), std::string::npos);
  EXPECT_NE(beginner_ai.find("policy-expectimax-1"), std::string::npos);

  const std::string hard =
      session.HandleBlocking(MakeRequest(8, "new_game", R"({"difficulty":"hard","seed":"7"})"));
  ASSERT_NE(hard.find(R"("ok":true)"), std::string::npos);
  const std::string hard_expert =
      session.HandleBlocking(MakeRequest(9, "ai_move", R"({"strength":"expert"})"));
  EXPECT_NE(hard_expert.find(R"("ok":true)"), std::string::npos);
  EXPECT_NE(hard_expert.find("policy-expectimax-3"), std::string::npos);
}

TEST(GameSessionTest, StateReportsSnapshotAndRulesetList) {
  GameSession session("");
  EXPECT_NE(session.Handle(MakeRequest(1, "state")).find("no_game"), std::string::npos);
  const std::string listed = session.Handle(MakeRequest(2, "list_rulesets"));
  EXPECT_NE(listed.find("hell-v1"), std::string::npos);
  ASSERT_NE(session.Handle(MakeRequest(3, "new_game", R"({"seed":"7"})")).find(R"("ok":true)"),
            std::string::npos);
  const std::string state = session.Handle(MakeRequest(4, "state"));
  EXPECT_NE(state.find(R"("board":[)"), std::string::npos);
  EXPECT_NE(state.find(R"("ruleset":"std-v1")"), std::string::npos);
}

TEST(GameSessionTest, HellStrongStrengthUsesExactSpawnerLookahead) {
  GameSession session("");
  const std::string hell =
      session.HandleBlocking(MakeRequest(1, "new_game", R"({"difficulty":"hell","seed":"42"})"));
  ASSERT_NE(hell.find(R"("ok":true)"), std::string::npos);
  const std::string standard =
      session.HandleBlocking(MakeRequest(2, "ai_move", R"({"strength":"standard"})"));
  EXPECT_NE(standard.find(R"("ok":true)"), std::string::npos);
  EXPECT_NE(standard.find("hell-exact-spawner-5"), std::string::npos);
  const std::string expert =
      session.HandleBlocking(MakeRequest(3, "ai_move", R"({"strength":"expert"})"));
  EXPECT_NE(expert.find(R"("ok":true)"), std::string::npos);
  EXPECT_NE(expert.find("hell-exact-spawner-6"), std::string::npos);
}

TEST(GameSessionTest, RestoreGameReplaysSeedAndMoveHistory) {
  GameSession session("");
  ASSERT_NE(
      session.HandleBlocking(MakeRequest(1, "new_game", R"({"difficulty":"hard","seed":"12345"})"))
          .find(R"("ok":true)"),
      std::string::npos);
  const std::array<const char*, 4> directions = {"up", "down", "left", "right"};
  const std::array<char, 4> saved = {'U', 'D', 'L', 'R'};
  std::string moves;
  for (int attempt = 0; attempt < 80 && moves.size() < 8; ++attempt) {
    const auto index = static_cast<std::size_t>(attempt % 4);
    const std::string response = session.HandleBlocking(
        MakeRequest(static_cast<std::uint64_t>(attempt) + 10U, "move",
                    std::string("{\"direction\":\"") + directions[index] + "\"}"));
    if (response.find(R"("moved":true)") != std::string::npos) {
      moves.push_back(saved[index]);
    }
  }
  ASSERT_EQ(moves.size(), 8U);
  const std::string before_restore = session.HandleBlocking(MakeRequest(500, "state"));
  const std::string restored = session.HandleBlocking(
      MakeRequest(501, "restore_game",
                  std::string(R"({"difficulty":"hard","seed":"12345","moves":")") + moves + "\"}"));
  ASSERT_NE(restored.find(R"("ok":true)"), std::string::npos) << restored;
  const std::string after_restore = session.HandleBlocking(MakeRequest(500, "state"));
  EXPECT_EQ(before_restore, after_restore);
  const std::string undo = session.HandleBlocking(MakeRequest(502, "undo"));
  EXPECT_NE(undo.find(R"("undone":true)"), std::string::npos);

  const std::string before_rejected = session.HandleBlocking(MakeRequest(500, "state"));
  const std::string rejected = session.HandleBlocking(
      MakeRequest(503, "restore_game", R"({"difficulty":"hard","seed":"12345","moves":"UX"})"));
  EXPECT_NE(rejected.find("bad_restore"), std::string::npos);
  const std::string after_rejected = session.HandleBlocking(MakeRequest(500, "state"));
  EXPECT_EQ(before_rejected, after_rejected);
}

}  // namespace
}  // namespace ai2048::session
