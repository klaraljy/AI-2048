#ifndef AI2048_SESSION_GAME_SESSION_H_
#define AI2048_SESSION_GAME_SESSION_H_

#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>

#include "core/board.h"
#include "core/deterministic_spawner.h"
#include "core/ruleset.h"
#include "protocol/protocol.h"

namespace ai2048::session {

struct AiJob {
  std::uint64_t id = 0;
  core::Board board{};
  core::RulesetId ruleset = core::RulesetId::kStdV1;
  std::string strength;
  std::uint64_t generation = 0;
  std::uint64_t state_seq = 0;
};

struct AiReply {
  bool ok = false;
  std::string result_or_message;
  std::string code = "ai_error";
};

[[nodiscard]] AiReply ComputeAi(const AiJob& job, const std::string& weights_path);

// Single-writer engine session shared by the Windows host and the Android JNI bridge. The
// session owns the active Game and its deterministic hell spawner; protocol requests are the
// only public mutation surface.
class GameSession {
 public:
  explicit GameSession(std::string weights_path);
  ~GameSession();
  GameSession(const GameSession&) = delete;
  GameSession& operator=(const GameSession&) = delete;
  GameSession(GameSession&&) = delete;
  GameSession& operator=(GameSession&&) = delete;

  // Fast synchronous operations (new_game/move/undo/state/list_rulesets/cancel_ai).
  [[nodiscard]] std::string Handle(const protocol::Request& request);
  // Complete request handler for a blocking transport (Android JNI). ai_move releases the
  // session mutex while searching and rejects a result if generation changed meanwhile.
  [[nodiscard]] std::string HandleBlocking(const protocol::Request& request);
  [[nodiscard]] std::optional<AiJob> PrepareAi(const protocol::Request& request,
                                               std::string* error);
  [[nodiscard]] bool IsCurrent(std::uint64_t generation);
  [[nodiscard]] std::string WeightsPathCopy();

 private:
  [[nodiscard]] std::string HandleLocked(const protocol::Request& request);
  [[nodiscard]] std::string NewGame(const protocol::Request& request);
  [[nodiscard]] std::string RestoreGame(const protocol::Request& request);
  [[nodiscard]] std::string Move(const protocol::Request& request);

  std::mutex mutex_;
  std::unique_ptr<core::DeterministicSpawner> hell_spawner_;
  std::optional<core::Game> game_;
  std::string weights_path_;
  std::uint64_t generation_ = 0;
};

}  // namespace ai2048::session

#endif  // AI2048_SESSION_GAME_SESSION_H_
