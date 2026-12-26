#include "core/spawn_policy.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace ai2048::core {
namespace {

constexpr std::array<int, 4> kRowDelta = {-1, 1, 0, 0};
constexpr std::array<int, 4> kColDelta = {0, 0, -1, 1};
constexpr std::uint64_t kHardAdjacencyWeight = 45;
constexpr std::uint64_t kHardPressureWeight = 30;
constexpr std::uint64_t kHardUniformWeight = 25;
constexpr std::uint32_t kStdFourWeight = 10;
constexpr std::uint32_t kEasyFourWeight = 5;
constexpr std::uint32_t kHardFourWeight = 20;

[[nodiscard]] std::size_t CellIndex(int row, int col) noexcept {
  return static_cast<std::size_t>(row) * static_cast<std::size_t>(kBoardSize) +
         static_cast<std::size_t>(col);
}

[[nodiscard]] std::uint32_t OccupiedInRow(const Board& board, int row) noexcept {
  std::uint32_t count = 0;
  for (int col = 0; col < kBoardSize; ++col) {
    if (board[CellIndex(row, col)] != kEmptyExponent) {
      ++count;
    }
  }
  return count;
}

[[nodiscard]] std::uint32_t OccupiedInColumn(const Board& board, int col) noexcept {
  std::uint32_t count = 0;
  for (int row = 0; row < kBoardSize; ++row) {
    if (board[CellIndex(row, col)] != kEmptyExponent) {
      ++count;
    }
  }
  return count;
}

[[nodiscard]] SpawnWeights UniformWeights(const Board& board, std::uint32_t four_weight) noexcept {
  SpawnWeights weights;
  weights.value_four_weight = four_weight;
  for (std::size_t index = 0; index < board.size(); ++index) {
    if (board[index] == kEmptyExponent) {
      weights.cell_weights[index] = 1;
      ++weights.total_weight;
    }
  }
  return weights;
}

// A intent: empty orthogonal neighbours of the highest-valued attachable tile(s).
// "Attachable" means the tile currently has at least one empty 4-neighbour.
[[nodiscard]] std::array<bool, kCellCount> AdjacencyTargets(const Board& board) noexcept {
  std::array<bool, kCellCount> targets{};
  std::uint8_t best = kEmptyExponent;

  for (int index = 0; index < kCellCount; ++index) {
    const auto position = static_cast<std::size_t>(index);
    const std::uint8_t exponent = board[position];
    if (exponent == kEmptyExponent) {
      continue;
    }
    const int row = index / kBoardSize;
    const int col = index % kBoardSize;
    bool attachable = false;
    for (std::size_t direction = 0; direction < kRowDelta.size(); ++direction) {
      const int next_row = row + kRowDelta[direction];
      const int next_col = col + kColDelta[direction];
      if (next_row < 0 || next_row >= kBoardSize || next_col < 0 || next_col >= kBoardSize) {
        continue;
      }
      if (board[CellIndex(next_row, next_col)] == kEmptyExponent) {
        attachable = true;
        break;
      }
    }
    if (!attachable) {
      continue;
    }
    if (best == kEmptyExponent || exponent > best) {
      best = exponent;
      targets.fill(false);
    }
    if (exponent == best) {
      for (std::size_t direction = 0; direction < kRowDelta.size(); ++direction) {
        const int next_row = row + kRowDelta[direction];
        const int next_col = col + kColDelta[direction];
        if (next_row < 0 || next_row >= kBoardSize || next_col < 0 || next_col >= kBoardSize) {
          continue;
        }
        const std::size_t next_index = CellIndex(next_row, next_col);
        if (board[next_index] == kEmptyExponent) {
          targets[next_index] = true;
        }
      }
    }
  }

  bool any = false;
  for (const bool target : targets) {
    any = any || target;
  }
  if (!any) {
    for (std::size_t index = 0; index < board.size(); ++index) {
      if (board[index] == kEmptyExponent) {
        targets[index] = true;
      }
    }
  }
  return targets;
}

[[nodiscard]] SpawnWeights HardWeights(const Board& board) noexcept {
  SpawnWeights weights;
  weights.value_four_weight = kHardFourWeight;
  const int empty_count = CountEmptyCells(board);
  if (empty_count == 0) {
    return weights;
  }

  const std::array<bool, kCellCount> adjacency = AdjacencyTargets(board);
  int adjacency_count = 0;
  for (const bool target : adjacency) {
    if (target) {
      ++adjacency_count;
    }
  }

  std::array<std::uint32_t, kCellCount> pressure_weights{};
  std::uint64_t pressure_sum = 0;
  for (std::size_t index = 0; index < board.size(); ++index) {
    if (board[index] != kEmptyExponent) {
      continue;
    }
    const int row = static_cast<int>(index) / kBoardSize;
    const int col = static_cast<int>(index) % kBoardSize;
    const std::uint32_t line_pressure =
        std::max(OccupiedInRow(board, row), OccupiedInColumn(board, col));
    const std::uint32_t weight = std::uint32_t{1} << line_pressure;
    pressure_weights[index] = weight;
    pressure_sum += weight;
  }

  const std::uint64_t n = static_cast<std::uint64_t>(empty_count);
  const std::uint64_t k = static_cast<std::uint64_t>(adjacency_count);
  weights.total_weight = static_cast<std::uint64_t>(kValueWeightTotal) * k * pressure_sum * n;
  for (std::size_t index = 0; index < board.size(); ++index) {
    if (board[index] != kEmptyExponent) {
      continue;
    }
    const std::uint64_t is_adjacent = adjacency[index] ? 1ULL : 0ULL;
    const std::uint64_t weight = kHardAdjacencyWeight * is_adjacent * pressure_sum * n +
                                 kHardPressureWeight * k * pressure_weights[index] * n +
                                 kHardUniformWeight * k * pressure_sum;
    weights.cell_weights[index] = weight;
  }
  return weights;
}

}  // namespace

SpawnWeights ComputeSpawnWeights(const Board& board, RulesetId ruleset) noexcept {
  switch (ruleset) {
    case RulesetId::kStdV1:
      return UniformWeights(board, kStdFourWeight);
    case RulesetId::kEasyV1:
      return UniformWeights(board, kEasyFourWeight);
    case RulesetId::kHardMixV1:
      return HardWeights(board);
    case RulesetId::kHellV1:
      return {};
  }
  return {};
}

std::optional<SpawnOutcome> SampleSpawn(const Board& board, RulesetId ruleset, Rng& rng) noexcept {
  const SpawnWeights weights = ComputeSpawnWeights(board, ruleset);
  if (weights.total_weight == 0) {
    return std::nullopt;
  }

  const std::uint32_t value_roll = rng.NextBounded(weights.value_total_weight);
  const std::uint8_t exponent = value_roll < weights.value_four_weight ? 2U : 1U;

  const std::uint32_t cell_roll = rng.NextBounded(static_cast<std::uint32_t>(weights.total_weight));
  std::uint64_t remaining = cell_roll;
  for (std::size_t index = 0; index < weights.cell_weights.size(); ++index) {
    const std::uint64_t weight = weights.cell_weights[index];
    if (weight == 0) {
      continue;
    }
    if (remaining < weight) {
      return SpawnOutcome{static_cast<int>(index), exponent};
    }
    remaining -= weight;
  }
  return std::nullopt;
}

}  // namespace ai2048::core
