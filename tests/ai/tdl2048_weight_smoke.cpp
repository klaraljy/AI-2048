#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <span>
#include <string>
#include <vector>

#include "ai/tdl2048_advisor.h"
#include "ai/tdl2048_bridge.h"
#include "core/board.h"
#include "core/game.h"
#include "core/rules.h"

namespace {

using ai2048::core::Board;
using ai2048::core::Direction;

[[nodiscard]] std::uint64_t MaxTileValue(const Board& board) {
  return ai2048::core::ExponentToValue(ai2048::core::MaxExponent(board));
}

bool CheckOpcodeMapping(std::string* error) {
  Board board{};
  board[0] = 1;
  const std::array<std::pair<int, Direction>, 4> mapping = {
      std::pair{0, Direction::kUp},
      {1, Direction::kRight},
      {2, Direction::kDown},
      {3, Direction::kLeft},
  };
  for (const auto& [opcode, direction] : mapping) {
    const auto upstream = ai2048::ai::tdl_bridge::ApplyUpstreamOpcode(board, opcode, error);
    const auto core = ai2048::core::Move(board, direction);
    const bool upstream_present = upstream.has_value();
    if (upstream_present != core.moved) {
      *error = "opcode/core legality mismatch for opcode " + std::to_string(opcode);
      return false;
    }
    if (upstream_present && upstream.value() != core.board) {
      *error = "opcode/core board mismatch for opcode " + std::to_string(opcode);
      return false;
    }
    if (upstream_present && opcode == 0) {
      *error = "up on the top-left single tile must be illegal";
      return false;
    }
  }
  return true;
}

bool ValidateMappingDuringPlay(ai2048::ai::Tdl2048Advisor& advisor, int depth_ply,
                               std::string* error) {
  auto game = ai2048::core::Game::New(ai2048::core::RulesetId::kStdV1, 123);
  if (!game.has_value()) {
    *error = "could not create core game";
    return false;
  }
  for (int step = 0; step < 40; ++step) {
    const auto snapshot = game->Snapshot();
    if (snapshot.game_over) {
      break;
    }
    const auto raw = ai2048::ai::tdl_bridge::PickMove(snapshot.board, depth_ply, error);
    if (!raw.has_value()) {
      return false;
    }
    const auto direction = advisor.Suggest(snapshot.board);
    if (!direction.has_value()) {
      *error = "advisor returned no direction";
      return false;
    }
    const auto upstream =
        ai2048::ai::tdl_bridge::ApplyUpstreamOpcode(snapshot.board, raw.value(), error);
    const auto core = ai2048::core::Move(snapshot.board, direction.value());
    if (!upstream.has_value() || !core.moved || upstream.value() != core.board) {
      *error =
          "advisor direction does not match the upstream opcode at step " + std::to_string(step);
      return false;
    }
    if (!game->ApplyMove(direction.value()).move.moved) {
      *error = "advisor returned a direction rejected by core";
      return false;
    }
  }
  return true;
}

}  // namespace

int main(int argc, char** argv) {
  const std::span<char*> args(argv, static_cast<std::size_t>(argc));
  if (argc < 2) {
    std::cerr << "usage: tdl2048_weight_smoke <4x6patt.w> [depth_ply=2] [games=20]\n";
    return 2;
  }
  const std::string weight_path = args[1];
  const int depth_ply = args.size() > 2 ? std::stoi(args[2]) : 2;
  const int games = args.size() > 3 ? std::stoi(args[3]) : 20;
  if (games < 1 || depth_ply < 1 || depth_ply > 12) {
    std::cerr << "invalid depth/games\n";
    return 2;
  }

  std::string error;
  const auto load_start = std::chrono::steady_clock::now();
  auto advisor = ai2048::ai::Tdl2048Advisor::Create(weight_path, depth_ply, &error);
  const auto load_end = std::chrono::steady_clock::now();
  if (!advisor.has_value()) {
    std::cerr << "advisor create failed: " << error << "\n";
    return 1;
  }
  const auto load_ms =
      std::chrono::duration_cast<std::chrono::milliseconds>(load_end - load_start).count();
  if (!CheckOpcodeMapping(&error) ||
      !ValidateMappingDuringPlay(advisor.value(), depth_ply, &error)) {
    std::cerr << "mapping validation failed: " << error << "\n";
    return 1;
  }
  std::cout << "weights_loaded=true depth_ply=" << depth_ply << " load_ms=" << load_ms
            << " mapping_validation=OK\n";

  std::vector<std::uint64_t> scores;
  std::vector<std::uint64_t> max_tiles;
  std::vector<std::uint64_t> steps_list;
  scores.reserve(static_cast<std::size_t>(games));
  max_tiles.reserve(static_cast<std::size_t>(games));
  steps_list.reserve(static_cast<std::size_t>(games));
  std::uint64_t total_move_ns = 0;
  std::uint64_t total_moves = 0;

  for (int game_index = 0; game_index < games; ++game_index) {
    auto game = ai2048::core::Game::New(ai2048::core::RulesetId::kStdV1,
                                        static_cast<std::uint64_t>(game_index));
    if (!game.has_value()) {
      std::cerr << "core game create failed at seed " << game_index << "\n";
      return 1;
    }
    std::uint64_t steps = 0;
    while (true) {
      const auto snapshot = game->Snapshot();
      if (snapshot.game_over) {
        break;
      }
      const auto move_start = std::chrono::steady_clock::now();
      const auto direction = advisor->Suggest(snapshot.board);
      const auto move_end = std::chrono::steady_clock::now();
      if (!direction.has_value()) {
        std::cerr << "advisor returned no direction at seed " << game_index << " step " << steps
                  << "\n";
        return 1;
      }
      total_move_ns += static_cast<std::uint64_t>(
          std::chrono::duration_cast<std::chrono::nanoseconds>(move_end - move_start).count());
      ++total_moves;
      if (!game->ApplyMove(direction.value()).move.moved) {
        std::cerr << "advisor direction rejected by core at seed " << game_index << " step "
                  << steps << "\n";
        return 1;
      }
      ++steps;
      if (steps > 200000U) {
        std::cerr << "suspiciously long game at seed " << game_index << "\n";
        return 1;
      }
    }
    const auto snapshot = game->Snapshot();
    scores.push_back(snapshot.score);
    max_tiles.push_back(MaxTileValue(snapshot.board));
    steps_list.push_back(steps);
    std::cout << "game=" << game_index << " seed=" << game_index << " score=" << snapshot.score
              << " max_tile=" << max_tiles.back() << " steps=" << steps << "\n";
  }

  std::vector<std::uint64_t> sorted_scores = scores;
  std::sort(sorted_scores.begin(), sorted_scores.end());
  std::uint64_t sum_scores = 0;
  for (const std::uint64_t score : scores) {
    sum_scores += score;
  }
  std::cout << std::fixed << std::setprecision(1) << "summary games=" << games
            << " avg_score=" << static_cast<double>(sum_scores) / static_cast<double>(games)
            << " median_score=" << sorted_scores[sorted_scores.size() / 2]
            << " avg_moves=" << static_cast<double>(total_moves) / static_cast<double>(games)
            << " avg_move_us="
            << static_cast<double>(total_move_ns) / static_cast<double>(total_moves) / 1000.0
            << "\n";
  return 0;
}
