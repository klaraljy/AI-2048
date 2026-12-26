#include "core/game.h"

#include <array>
#include <cstddef>

#include "core/deterministic_spawner.h"

namespace ai2048::core {
namespace {

constexpr std::array<Direction, 4> kDirections = {Direction::kUp, Direction::kDown,
                                                  Direction::kLeft, Direction::kRight};

}  // namespace

Game::Game(RulesetId ruleset, std::uint64_t seed) noexcept : ruleset_(ruleset), rng_(seed) {}

std::optional<Game> Game::New(RulesetId ruleset, std::uint64_t seed,
                              DeterministicSpawner* deterministic_spawner) {
  if (ruleset == RulesetId::kHellV1) {
    if (deterministic_spawner == nullptr) {
      return std::nullopt;
    }
  } else if (!IsStochasticRuleset(ruleset)) {
    return std::nullopt;
  }
  Game game(ruleset, seed);
  game.deterministic_spawner_ = deterministic_spawner;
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
  const RulesetId opening_ruleset = ruleset_ == RulesetId::kHellV1 ? RulesetId::kStdV1 : ruleset_;
  auto spawn = SampleSpawn(board_, opening_ruleset, rng_);
  if (!spawn.has_value()) {
    return std::nullopt;
  }
  board_[static_cast<std::size_t>(spawn->cell)] = spawn->exponent;
  return spawn;
}

std::optional<SpawnOutcome> Game::SpawnPostMove() noexcept {
  std::optional<SpawnOutcome> spawn;
  if (ruleset_ == RulesetId::kHellV1) {
    if (deterministic_spawner_ == nullptr) {
      return std::nullopt;
    }
    spawn = deterministic_spawner_->ChooseSpawn(board_);
  } else {
    spawn = SampleSpawn(board_, ruleset_, rng_);
  }
  if (!spawn.has_value()) {
    return std::nullopt;
  }
  if (spawn->cell < 0 || spawn->cell >= kCellCount) {
    return std::nullopt;
  }
  const auto position = static_cast<std::size_t>(spawn->cell);
  if (board_[position] != kEmptyExponent || (spawn->exponent != 1U && spawn->exponent != 2U)) {
    return std::nullopt;
  }
  board_[position] = spawn->exponent;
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
  outcome.spawn = SpawnPostMove();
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
