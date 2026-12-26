#include "protocol/protocol.h"

#include <gtest/gtest.h>

#include <string>

#include "core/game.h"

namespace ai2048::protocol {
namespace {

TEST(ProtocolTest, ParsesTypedRequestAndPayloadScalars) {
  std::string error;
  const auto request = ParseRequest(
      R"({"id":7,"op":"new_game","payload":{"difficulty":"hard","seed":"123","flag":true},"extra":{"x":[1,2]}})",
      &error);
  ASSERT_TRUE(request.has_value()) << error;
  EXPECT_EQ(request->id, 7U);
  EXPECT_EQ(request->op, "new_game");
  EXPECT_EQ(request->payload.at("difficulty"), "hard");
  EXPECT_EQ(request->payload.at("seed"), "123");
  EXPECT_EQ(request->payload.at("flag"), "true");
}

TEST(ProtocolTest, ParsesEscapedStringsAndRejectsMalformedText) {
  std::string error;
  auto request = ParseRequest(R"({"id":1,"op":"move","payload":{"direction":"up"}})", &error);
  ASSERT_TRUE(request.has_value());
  EXPECT_EQ(request->payload.at("direction"), "up");
  EXPECT_FALSE(ParseRequest(R"({"id":1,"op":"move",})", &error).has_value());
  EXPECT_FALSE(error.empty());
  EXPECT_FALSE(ParseRequest(R"({"id":1,"op":"move","payload":[]})", &error).has_value());
  EXPECT_FALSE(ParseRequest(R"({"id":1,"payload":{}})", &error).has_value());
}

TEST(ProtocolTest, SnapshotJsonContainsCoreStateAndCanUndo) {
  auto game = core::Game::New(core::RulesetId::kStdV1, 7U);
  ASSERT_TRUE(game.has_value());
  const std::string before = SnapshotJson(game->Snapshot(), game->undo_depth() > 0U);
  EXPECT_NE(before.find(R"("board":[)"), std::string::npos);
  EXPECT_NE(before.find(R"("ruleset":"std-v1")"), std::string::npos);
  EXPECT_NE(before.find(R"("can_undo":false)"), std::string::npos);
  ASSERT_TRUE(game->ApplyMove(core::Direction::kLeft).move.moved);
  const std::string after = SnapshotJson(game->Snapshot(), game->undo_depth() > 0U);
  EXPECT_NE(after.find(R"("can_undo":true)"), std::string::npos);
  EXPECT_NE(after.find(R"("game_over":false)"), std::string::npos);
}

TEST(ProtocolTest, BuildsEscapedResponses) {
  const std::string error = ErrorResponse(9U, "bad_op", "say \"hi\"");
  EXPECT_NE(error.find(R"("id":9)"), std::string::npos);
  EXPECT_NE(error.find(R"("ok":false)"), std::string::npos);
  EXPECT_NE(error.find(R"(say \"hi\")"), std::string::npos);
  const std::string ok = OkResponse(10U, R"({"value":1})");
  EXPECT_NE(ok.find(R"("id":10)"), std::string::npos);
  EXPECT_NE(ok.find(R"("value":1)"), std::string::npos);
}

}  // namespace
}  // namespace ai2048::protocol
