#include "session/game_session.h"

#include <chrono>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "ai/adversarial_spawner.h"
#if AI2048_ENABLE_AI
#include "ai/adversarial_advisor.h"
#include "ai/hell_exact_advisor.h"
#include "ai/policy_expectimax_advisor.h"
#include "ai/tdl2048_advisor.h"
#endif
#include "core/game.h"
#include "protocol/protocol.h"

namespace ai2048::session {
namespace ai = ai2048::ai;
namespace core = ai2048::core;
namespace protocol = ai2048::protocol;

namespace {

constexpr std::uint64_t kDecimalBase = 10U;
constexpr unsigned int kSeedEntropyShift = 32U;
constexpr std::size_t kMaxRestoreMoves = 1000000U;

#if AI2048_ENABLE_AI
constexpr int kTdlDepthNormal = 2;
constexpr int kTdlDepthStandard = 3;
constexpr int kTdlDepthStrong = 4;
constexpr int kPolicyDepthNormal = 1;
constexpr int kPolicyDepthStrong = 2;
constexpr int kHardExpertDepth = 3;
constexpr int kExactHellStandardDepth = 5;
constexpr int kExactHellStrongDepth = 6;

[[nodiscard]] int PolicyFallbackDepth(core::RulesetId ruleset, std::string_view strength) {
  int depth = (strength == "standard" || strength == "strong" || strength == "expert")
                  ? kPolicyDepthStrong
                  : kPolicyDepthNormal;
  // Keep the tuned hard+expert fallback at 3 ply. Android uses TDL when its packaged weights
  // load; this fallback is only for a missing/unreadable weight file, where score quality takes
  // priority over the 3-ply latency (the Android engine is now optimized with -O2).
  if (ruleset == core::RulesetId::kHardMixV1 && strength == "expert") {
    depth = kHardExpertDepth;
  }
  return depth;
}
#endif

void SetError(std::string* error, const std::string& message) {
  if (error != nullptr) {
    *error = message;
  }
}

[[nodiscard]] std::optional<core::RulesetId> DifficultyToRuleset(std::string_view difficulty) {
  if (difficulty == "normal" || difficulty == "std-v1") {
    return core::RulesetId::kStdV1;
  }
  if (difficulty == "easy" || difficulty == "easy-v1") {
    return core::RulesetId::kEasyV1;
  }
  if (difficulty == "hard" || difficulty == "hard-mix-v1") {
    return core::RulesetId::kHardMixV1;
  }
  if (difficulty == "hell" || difficulty == "hell-v1") {
    return core::RulesetId::kHellV1;
  }
  return std::nullopt;
}

[[nodiscard]] std::optional<core::Direction> ParseDirection(std::string_view text) {
  if (text == "up") {
    return core::Direction::kUp;
  }
  if (text == "down") {
    return core::Direction::kDown;
  }
  if (text == "left") {
    return core::Direction::kLeft;
  }
  if (text == "right") {
    return core::Direction::kRight;
  }
  return std::nullopt;
}

[[nodiscard]] std::optional<core::Direction> ParseRestoreDirection(char character) {
  switch (character) {
    case 'U':
      return core::Direction::kUp;
    case 'D':
      return core::Direction::kDown;
    case 'L':
      return core::Direction::kLeft;
    case 'R':
      return core::Direction::kRight;
    default:
      return std::nullopt;
  }
}

[[nodiscard]] std::optional<std::uint64_t> ParseSeed(std::string_view text) {
  if (text.empty()) {
    return std::nullopt;
  }
  std::uint64_t value = 0;
  for (const char digit_character : text) {
    if (digit_character < '0' || digit_character > '9') {
      return std::nullopt;
    }
    const auto digit = static_cast<std::uint64_t>(digit_character - '0');
    if (value > (UINT64_MAX - digit) / kDecimalBase) {
      return std::nullopt;
    }
    value = value * kDecimalBase + digit;
  }
  return value;
}

[[nodiscard]] std::string GenerateSeed() {
  std::random_device device;
  const auto now = static_cast<std::uint64_t>(
      std::chrono::high_resolution_clock::now().time_since_epoch().count());
  return std::to_string(now ^ (static_cast<std::uint64_t>(device()) << kSeedEntropyShift));
}

[[nodiscard]] std::string SnapshotResponse(const core::Game& game) {
  return "\"snapshot\":" + protocol::SnapshotJson(game.Snapshot(), game.undo_depth() > 0U);
}

[[nodiscard]] std::string StepJson(const core::MoveOutcome& outcome,
                                   const std::vector<core::TileMove>& trace) {
  std::string result = "{\"moved\":" + std::string(outcome.move.moved ? "true" : "false");
  result += ",\"spawned\":" + std::string(outcome.spawn.has_value() ? "true" : "false");
  result += ",\"spawn\":";
  if (outcome.spawn.has_value()) {
    const auto& spawn = outcome.spawn.value();
    result += "{\"row\":" + std::to_string(spawn.cell / core::kBoardSize);
    result += ",\"col\":" + std::to_string(spawn.cell % core::kBoardSize);
    result += ",\"exponent\":" + std::to_string(spawn.exponent) + "}";
  } else {
    result += "null";
  }
  result += ",\"moves\":[";
  bool first = true;
  for (const core::TileMove& move : trace) {
    if (!first) {
      result.push_back(',');
    }
    first = false;
    result += "{\"fromRow\":" + std::to_string(move.from_row);
    result += ",\"fromCol\":" + std::to_string(move.from_col);
    result += ",\"toRow\":" + std::to_string(move.to_row);
    result += ",\"toCol\":" + std::to_string(move.to_col);
    result += ",\"exponent\":" + std::to_string(move.exponent);
    result += ",\"merged\":" + std::string(move.merged ? "true" : "false") + "}";
  }
  result += "],\"gained\":" + std::to_string(outcome.move.score_gained);
  result += ",\"overflow\":" + std::string(outcome.move.overflow ? "true" : "false") + "}";
  return result;
}

}  // namespace

GameSession::GameSession(std::string weights_path)
    : hell_spawner_(std::make_unique<ai::AdversarialSpawner>()),
      weights_path_(std::move(weights_path)) {}

GameSession::~GameSession() = default;

std::string GameSession::Handle(const protocol::Request& request) {
  const std::lock_guard<std::mutex> lock(mutex_);
  return HandleLocked(request);
}

std::string GameSession::HandleBlocking(const protocol::Request& request) {
  if (request.op != "ai_move") {
    return Handle(request);
  }
  std::string error;
  const auto job = PrepareAi(request, &error);
  if (!job.has_value()) {
    return protocol::ErrorResponse(request.id, "ai_error", error);
  }
  const std::string weights_path = WeightsPathCopy();
  const AiReply reply = ComputeAi(*job, weights_path);
  if (!IsCurrent(job->generation)) {
    return protocol::ErrorResponse(request.id, "stale_ai",
                                   "AI result was cancelled because the game state changed");
  }
  if (reply.ok) {
    return protocol::OkResponse(request.id, reply.result_or_message);
  }
  return protocol::ErrorResponse(request.id, reply.code, reply.result_or_message);
}

std::optional<AiJob> GameSession::PrepareAi(const protocol::Request& request, std::string* error) {
  const std::lock_guard<std::mutex> lock(mutex_);
  if (!game_.has_value()) {
    SetError(error, "no active game");
    return std::nullopt;
  }
  const core::GameSnapshot snapshot = game_->Snapshot();
  if (snapshot.game_over) {
    SetError(error, "game is over");
    return std::nullopt;
  }
  std::string strength = "normal";
  const auto found = request.payload.find("strength");
  if (found != request.payload.end()) {
    strength = found->second;
  }
  if (strength != "normal" && strength != "strong" && strength != "beginner" &&
      strength != "standard" && strength != "expert") {
    SetError(error, "strength must be normal, strong, beginner, standard, or expert");
    return std::nullopt;
  }
  AiJob job;
  job.id = request.id;
  job.board = snapshot.board;
  job.ruleset = snapshot.ruleset;
  job.strength = strength;
  job.generation = generation_;
  job.state_seq = snapshot.state_seq;
  return job;
}

bool GameSession::IsCurrent(std::uint64_t generation) {
  const std::lock_guard<std::mutex> lock(mutex_);
  return generation == generation_;
}

std::string GameSession::WeightsPathCopy() {
  const std::lock_guard<std::mutex> lock(mutex_);
  return weights_path_;
}

std::string GameSession::HandleLocked(const protocol::Request& request) {
  if (request.op == "new_game") {
    return NewGame(request);
  }
  if (request.op == "restore_game") {
    return RestoreGame(request);
  }
  if (request.op == "state") {
    if (!game_.has_value()) {
      return protocol::ErrorResponse(request.id, "no_game", "no active game");
    }
    return protocol::OkResponse(request.id, "{" + SnapshotResponse(*game_) + "}");
  }
  if (request.op == "list_rulesets") {
    return protocol::OkResponse(
        request.id, "{\"rulesets\":[\"std-v1\",\"easy-v1\",\"hard-mix-v1\",\"hell-v1\"]}");
  }
  if (request.op == "cancel_ai") {
    ++generation_;
    return protocol::OkResponse(request.id, "{\"cancelled\":true}");
  }
  if (!game_.has_value()) {
    return protocol::ErrorResponse(request.id, "no_game", "no active game");
  }
  if (request.op == "move") {
    return Move(request);
  }
  if (request.op == "undo") {
    const bool undone = game_->Undo();
    if (undone) {
      ++generation_;
    }
    const std::string result = "{\"undone\":" + std::string(undone ? "true" : "false") + "," +
                               SnapshotResponse(*game_) + "}";
    return protocol::OkResponse(request.id, result);
  }
  return protocol::ErrorResponse(request.id, "unknown_op", "unknown operation");
}

std::string GameSession::NewGame(const protocol::Request& request) {
  std::string difficulty = "normal";
  const auto found = request.payload.find("difficulty");
  if (found != request.payload.end()) {
    difficulty = found->second;
  }
  const auto ruleset = DifficultyToRuleset(difficulty);
  if (!ruleset.has_value()) {
    return protocol::ErrorResponse(request.id, "bad_difficulty", "unknown difficulty");
  }
  std::string seed_text = GenerateSeed();
  const auto seed_found = request.payload.find("seed");
  if (seed_found != request.payload.end()) {
    seed_text = seed_found->second;
  }
  const auto seed = ParseSeed(seed_text);
  if (!seed.has_value()) {
    return protocol::ErrorResponse(request.id, "bad_seed", "seed must be an unsigned integer");
  }
  auto game = core::Game::New(*ruleset, *seed,
                              *ruleset == core::RulesetId::kHellV1 ? hell_spawner_.get() : nullptr);
  if (!game.has_value()) {
    game_.reset();
    return protocol::ErrorResponse(request.id, "new_game_failed", "could not create game");
  }
  game_ = std::move(game.value());
  ++generation_;
  std::string result = "{\"seed\":\"" + std::to_string(*seed) + "\",";
  result += SnapshotResponse(*game_);
  result += "}";
  return protocol::OkResponse(request.id, result);
}

// Rebuilds the exact engine state from the saved seed and active move sequence. This keeps the
// rules, RNG, deterministic hell spawner and undo history in one place: the C++ core.
std::string GameSession::RestoreGame(const protocol::Request& request) {
  std::string difficulty = "normal";
  const auto difficulty_found = request.payload.find("difficulty");
  if (difficulty_found != request.payload.end()) {
    difficulty = difficulty_found->second;
  }
  const auto ruleset = DifficultyToRuleset(difficulty);
  if (!ruleset.has_value()) {
    return protocol::ErrorResponse(request.id, "bad_difficulty", "unknown difficulty");
  }
  const auto seed_found = request.payload.find("seed");
  if (seed_found == request.payload.end()) {
    return protocol::ErrorResponse(request.id, "bad_seed", "seed is required for restore");
  }
  const auto seed = ParseSeed(seed_found->second);
  if (!seed.has_value()) {
    return protocol::ErrorResponse(request.id, "bad_seed", "seed must be an unsigned integer");
  }
  std::string moves;
  const auto moves_found = request.payload.find("moves");
  if (moves_found != request.payload.end()) {
    moves = moves_found->second;
  }
  if (moves.size() > kMaxRestoreMoves) {
    return protocol::ErrorResponse(request.id, "bad_restore", "saved move sequence is too long");
  }
  auto game = core::Game::New(*ruleset, *seed,
                              *ruleset == core::RulesetId::kHellV1 ? hell_spawner_.get() : nullptr);
  if (!game.has_value()) {
    return protocol::ErrorResponse(request.id, "new_game_failed", "could not create game");
  }
  for (const char character : moves) {
    const auto direction = ParseRestoreDirection(character);
    if (!direction.has_value()) {
      return protocol::ErrorResponse(request.id, "bad_restore",
                                     "saved move sequence contains an invalid direction");
    }
    const core::MoveOutcome outcome = game->ApplyMove(direction.value());
    if (!outcome.move.moved) {
      return protocol::ErrorResponse(request.id, "bad_restore",
                                     "saved move sequence cannot be replayed");
    }
  }
  game_ = std::move(game.value());
  ++generation_;
  std::string result = "{\"seed\":\"" + std::to_string(*seed) + "\",";
  result += SnapshotResponse(*game_);
  result += "}";
  return protocol::OkResponse(request.id, result);
}

std::string GameSession::Move(const protocol::Request& request) {
  if (!game_.has_value()) {
    return protocol::ErrorResponse(request.id, "no_game", "no active game");
  }
  const auto found = request.payload.find("direction");
  if (found == request.payload.end()) {
    return protocol::ErrorResponse(request.id, "bad_direction", "direction is required");
  }
  const auto direction = ParseDirection(found->second);
  if (!direction.has_value()) {
    return protocol::ErrorResponse(request.id, "bad_direction", "unknown direction");
  }
  const core::Board before = game_.value().Snapshot().board;
  const std::vector<core::TileMove> trace = core::MoveTileTrace(before, direction.value());
  const core::MoveOutcome outcome = game_.value().ApplyMove(direction.value());
  if (outcome.move.moved) {
    ++generation_;
  }
  std::string result = "{\"moved\":" + std::string(outcome.move.moved ? "true" : "false");
  result += ",\"score_gained\":" + std::to_string(outcome.move.score_gained) + ",";
  result += SnapshotResponse(game_.value());
  result += ",\"step\":" + StepJson(outcome, trace);
  result += "}";
  return protocol::OkResponse(request.id, result);
}

#if AI2048_ENABLE_AI
AiReply ComputeAi(const AiJob& job, const std::string& weights_path) {
  std::string error;
  std::optional<core::Direction> direction;
  std::string label;
  if (job.ruleset == core::RulesetId::kStdV1) {
    int depth = kTdlDepthNormal;
    if (job.strength == "strong" || job.strength == "expert") {
      depth = kTdlDepthStrong;
    } else if (job.strength == "standard") {
      depth = kTdlDepthStandard;
    }
    if (!weights_path.empty()) {
      auto tdl = ai::Tdl2048Advisor::Create(weights_path, depth, &error);
      if (tdl.has_value()) {
        direction = tdl->Suggest(job.board);
        label = "tdl2048+" + std::to_string(depth) + "p";
      }
    }
    // Android does not ship the 805 MB TDL weight file. A missing or unreadable weight file must
    // not make standard 2048 unplayable, so use the same first-party chance-aware fallback as
    // easy/hard. Keep it at 1/2 player moves: the 3-ply fallback is much slower interactively, and
    // the fallback is explicitly weaker than TDL2048+ rather than a substitute for tuned strength.
    if (!direction.has_value()) {
      error.clear();
      const int fallback_depth = PolicyFallbackDepth(job.ruleset, job.strength);
      label = "policy-expectimax-" + std::to_string(fallback_depth);
      auto advisor = ai::PolicyExpectimaxAdvisor::Create(job.ruleset, fallback_depth, &error);
      if (!advisor.has_value()) {
        return {false, error, "ai_error"};
      }
      direction = advisor->Suggest(job.board);
    }
  } else if (job.ruleset == core::RulesetId::kHellV1) {
    int exact_depth = 0;
    if (job.strength == "strong" || job.strength == "expert") {
      exact_depth = kExactHellStrongDepth;
    } else if (job.strength == "standard") {
      exact_depth = kExactHellStandardDepth;
    }
    if (exact_depth > 0) {
      auto exact = ai::HellExactAdvisor::Create(exact_depth, &error);
      if (exact.has_value()) {
        direction = exact->Suggest(job.board);
        label = "hell-exact-spawner-" + std::to_string(exact_depth);
      }
    }
    if (!direction.has_value()) {
      const int depth =
          (job.strength == "strong" || job.strength == "standard" || job.strength == "expert")
              ? kPolicyDepthStrong
              : kPolicyDepthNormal;
      label = "adversarial-minimax-" + std::to_string(depth);
      auto advisor = ai::AdversarialAdvisor::Create(depth, &error);
      if (!advisor.has_value()) {
        return {false, error, "ai_error"};
      }
      direction = advisor->Suggest(job.board);
    }
  } else {
    int depth = (job.strength == "strong" || job.strength == "standard" || job.strength == "expert")
                    ? kPolicyDepthStrong
                    : kPolicyDepthNormal;
    if (job.ruleset == core::RulesetId::kHardMixV1 && job.strength == "expert") {
      depth = kHardExpertDepth;
    }
    // TDL's pretrained 4x6patt search also plays the stochastic easy/hard rulesets much
    // stronger than the shallow first-party heuristic. Its chance model remains the upstream
    // standard 0.9/0.1 approximation, so this is a deliberate cross-ruleset reuse; the
    // first-party chance-aware PolicyExpectimax remains the fallback when weights are absent.
    if (!weights_path.empty()) {
      auto tdl = ai::Tdl2048Advisor::Create(weights_path, depth, &error);
      if (tdl.has_value()) {
        direction = tdl->Suggest(job.board);
        label = "tdl2048+" + std::to_string(depth) + "p";
      }
    }
    if (!direction.has_value()) {
      error.clear();
      const int fallback_depth = PolicyFallbackDepth(job.ruleset, job.strength);
      label = "policy-expectimax-" + std::to_string(fallback_depth);
      auto advisor = ai::PolicyExpectimaxAdvisor::Create(job.ruleset, fallback_depth, &error);
      if (!advisor.has_value()) {
        return {false, error, "ai_error"};
      }
      direction = advisor->Suggest(job.board);
    }
  }
  if (!direction.has_value()) {
    return {false, "AI returned no direction", "ai_error"};
  }
  std::string result = "{\"direction\":";
  const std::string direction_name = core::DirectionName(direction.value());
  result += "\"" + direction_name + "\",";
  result += "\"state_seq\":" + std::to_string(job.state_seq) + ",\"ai\":\"" + label + "\"}";
  return {true, result, ""};
}
#else
AiReply ComputeAi(const AiJob& /*job*/, const std::string& /*weights_path*/) {
  return {false, "move AI is disabled in this no-AI edition", "ai_unavailable"};
}
#endif

}  // namespace ai2048::session
