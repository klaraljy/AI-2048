#include "core/game.h"

#include <array>

namespace ai2048::core {
namespace {

constexpr std::array<Direction, 4> kDirections = {Direction::kUp, Direction::kDown,
                                                  Direction::kLeft, Direction::kRight};

}  // namespace

Game::Game(RulesetId ruleset, std::uint64_t seed) noexcept : ruleset_(ruleset), rng_(seed) {}

std::optional<Game> Game::New(RulesetId ruleset, std::uint64_t seed) {
  if (!IsStochasticRuleset(ruleset)) {
    return std::nullopt;
  }
  Game game(ruleset, seed);
  if (!game.SpawnOne().has_value()) {
    return std::nullopt;
  }
  if (!game.SpawnOne().has_value()) {
    return std::nullopt;
  }
  game.game_over_ = !HasLegalMove(game.board_);
  return game;
}

std::optional<SpawnOutcome> Game::SpawnOne() noexcept {
  auto spawn = SampleSpawn(board_, ruleset_, rng_);
  if (!spawn.has_value()) {
    return std::nullopt;
  }
  board_[static_cast<std::size_t>(spawn->cell)] = spawn->exponent;
  return spawn;
}

void Game::PushHistory(const HistoryEntry& entry) {
  if (history_.size() >= kMaxUndoDepth) {
    history_.erase(history_.begin());
  }
  history_.push_back(entry);
}

MoveOutcome Game::ApplyMove(Direction direction) {
  MoveOutcome outcome;
  if (game_over_) {
    outcome.snapshot = Snapshot();
    return outcome;
  }

  MoveResult move = Move(board_, direction);
  if (!move.moved) {
    outcome.move = move;
    outcome.snapshot = Snapshot();
    return outcome;
  }

  HistoryEntry previous;
  previous.board = board_;
  previous.score = score_;
  previous.step_count = step_count_;
  previous.rng_state = rng_.state();
  previous.game_over = game_over_;
  PushHistory(previous);

  board_ = move.board;
  score_ += move.score_gained;
  ++step_count_;
  outcome.move = move;
  outcome.spawn = SpawnOne();
  game_over_ = !HasLegalMove(board_);
  ++state_seq_;
  outcome.snapshot = Snapshot();
  return outcome;
}

bool Game::Undo() {
  if (history_.empty()) {
    return false;
  }
  const HistoryEntry previous = history_.back();
  history_.pop_back();
  board_ = previous.board;
  score_ = previous.score;
  step_count_ = previous.step_count;
  rng_.set_state(previous.rng_state);
  game_over_ = previous.game_over;
  ++state_seq_;
  return true;
}

GameSnapshot Game::Snapshot() const {
  GameSnapshot snapshot;
  snapshot.board = board_;
  snapshot.score = score_;
  snapshot.step_count = step_count_;
  snapshot.state_seq = state_seq_;
  snapshot.ruleset = ruleset_;
  snapshot.game_over = game_over_;
  if (!game_over_) {
    for (const Direction direction : kDirections) {
      snapshot.legal_directions.at(static_cast<std::size_t>(direction)) =
          Move(board_, direction).moved;
    }
  }
  return snapshot;
}

}  // namespace ai2048::core
