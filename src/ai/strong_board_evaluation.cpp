#include "ai/strong_board_evaluation.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

namespace ai2048::ai {
namespace {

constexpr int kSnakeMaxWeight = 16;
constexpr double kSnakeNormalization = 136.0;
constexpr double kCellCount = 16.0;
constexpr std::size_t kLineSize = static_cast<std::size_t>(core::kBoardSize);
constexpr std::array<double, 4> kAnchorFactors = {1.0, 0.2, -0.6, -1.2};

struct StrongEvaluationWeights {
  double empty;
  double empty_late;
  int empty_late_threshold;
  double monotonicity;
  double smoothness;
  double merge;
  double corner;
  double snake;
  double corner_control;
};

constexpr StrongEvaluationWeights kStochasticWeights = {
    .empty = 400.0,
    .empty_late = 700.0,
    .empty_late_threshold = 3,
    .monotonicity = 1200.0,
    .smoothness = 32.0,
    .merge = 750.0,
    .corner = 2200.0,
    .snake = 25.0,
    .corner_control = 100.0,
};

constexpr StrongEvaluationWeights kAdversarialWeights = {
    .empty = 400.0,
    .empty_late = 700.0,
    .empty_late_threshold = 3,
    .monotonicity = 1200.0,
    .smoothness = 32.0,
    .merge = 750.0,
    .corner = 2200.0,
    .snake = 15.0,
    .corner_control = 100.0,
};

struct SnakeTemplate {
  std::array<int, core::kCellCount> weights{};
};

[[nodiscard]] constexpr SnakeTemplate MakeSnakeTemplate(std::array<int, 2> origin) noexcept {
  SnakeTemplate result;
  const int row0 = origin[0];
  const int col0 = origin[1];
  const int row_step = row0 == 0 ? 1 : -1;
  const int col_step = col0 == 0 ? 1 : -1;
  int weight = kSnakeMaxWeight;
  for (int i = 0; i < core::kBoardSize; ++i) {
    const int row = row0 + i * row_step;
    for (int j = 0; j < core::kBoardSize; ++j) {
      const int logical_col = (i % 2 == 0) ? j : core::kBoardSize - 1 - j;
      const int col = col0 + logical_col * col_step;
      result.weights[static_cast<std::size_t>(row * core::kBoardSize) +
                     static_cast<std::size_t>(col)] = weight--;
    }
  }
  return result;
}

constexpr std::array<SnakeTemplate, 4> kSnakeTemplates = {
    MakeSnakeTemplate({0, 0}),
    MakeSnakeTemplate({0, core::kBoardSize - 1}),
    MakeSnakeTemplate({core::kBoardSize - 1, 0}),
    MakeSnakeTemplate({core::kBoardSize - 1, core::kBoardSize - 1}),
};

[[nodiscard]] std::array<int, core::kBoardSize> ExtractLine(const core::Board& board, int line,
                                                            bool column) noexcept {
  std::array<int, core::kBoardSize> values{};
  for (int i = 0; i < core::kBoardSize; ++i) {
    const int row = column ? i : line;
    const int col = column ? line : i;
    values[static_cast<std::size_t>(i)] = static_cast<int>(
        board[static_cast<std::size_t>(row) * kLineSize + static_cast<std::size_t>(col)]);
  }
  return values;
}

[[nodiscard]] double LineMonotonicity(const std::array<int, core::kBoardSize>& values) noexcept {
  std::array<int, core::kBoardSize> compact{};
  int count = 0;
  for (const int exponent : values) {
    if (exponent != core::kEmptyExponent) {
      compact[static_cast<std::size_t>(count++)] = exponent;
    }
  }
  int increasing_penalty = 0;
  int decreasing_penalty = 0;
  for (int i = 0; i + 1 < count; ++i) {
    const auto left = static_cast<std::size_t>(i);
    const int difference = compact[left] - compact[left + 1U];
    if (difference > 0) {
      increasing_penalty += difference;
    } else {
      decreasing_penalty -= difference;
    }
  }
  return -static_cast<double>(std::min(increasing_penalty, decreasing_penalty));
}

[[nodiscard]] double LineSmoothness(const std::array<int, core::kBoardSize>& values) noexcept {
  int penalty = 0;
  for (std::size_t i = 0; i + 1U < values.size(); ++i) {
    if (values[i] != core::kEmptyExponent && values[i + 1U] != core::kEmptyExponent) {
      penalty += std::abs(values[i] - values[i + 1U]);
    }
  }
  return -static_cast<double>(penalty);
}

[[nodiscard]] double LineMergePotential(const std::array<int, core::kBoardSize>& values) noexcept {
  int pairs = 0;
  for (std::size_t i = 0; i + 1U < values.size(); ++i) {
    if (values[i] != core::kEmptyExponent && values[i] == values[i + 1U]) {
      ++pairs;
    }
  }
  return static_cast<double>(pairs);
}

[[nodiscard]] double CornerControlFactor(int distance) noexcept {
  if (distance == 0) {
    return kAnchorFactors[0];
  }
  if (distance == 1) {
    return kAnchorFactors[1];
  }
  if (distance == 2) {
    return kAnchorFactors[2];
  }
  return kAnchorFactors[3];
}

[[nodiscard]] double EvaluateWithWeights(const core::Board& board,
                                         const StrongEvaluationWeights& weights) noexcept {
  int empty_cells = 0;
  int max_exponent = 0;
  int max_index = 0;
  std::array<double, 4> snake_sums{};
  for (int index = 0; index < core::kCellCount; ++index) {
    const auto position = static_cast<std::size_t>(index);
    const int exponent = static_cast<int>(board[position]);
    if (exponent == core::kEmptyExponent) {
      ++empty_cells;
      continue;
    }
    const double value = static_cast<double>(core::ExponentToValue(board[position]));
    for (std::size_t template_index = 0; template_index < kSnakeTemplates.size();
         ++template_index) {
      snake_sums[template_index] +=
          value * static_cast<double>(kSnakeTemplates[template_index].weights[position]);
    }
    if (exponent > max_exponent) {
      max_exponent = exponent;
      max_index = index;
    }
  }

  double score = static_cast<double>(empty_cells) *
                 (empty_cells <= weights.empty_late_threshold ? weights.empty_late : weights.empty);
  double monotonicity = 0.0;
  double smoothness = 0.0;
  double merge = 0.0;
  for (int line = 0; line < core::kBoardSize; ++line) {
    for (const bool column : {false, true}) {
      const std::array<int, core::kBoardSize> values = ExtractLine(board, line, column);
      monotonicity += LineMonotonicity(values);
      smoothness += LineSmoothness(values);
      merge += LineMergePotential(values);
    }
  }
  score += monotonicity * weights.monotonicity;
  score += smoothness * weights.smoothness;
  score += merge * weights.merge;

  std::size_t snake_choice = 0;
  const int max_row = max_index / core::kBoardSize;
  const int max_col = max_index % core::kBoardSize;
  const bool top = max_row == 0;
  const bool bottom = max_row == core::kBoardSize - 1;
  const bool left = max_col == 0;
  const bool right = max_col == core::kBoardSize - 1;
  if (max_exponent > 0) {
    if (top && left) {
      snake_choice = 0U;
    } else if (top && right) {
      snake_choice = 1U;
    } else if (bottom && left) {
      snake_choice = 2U;
    } else if (bottom && right) {
      snake_choice = 3U;
    } else {
      snake_choice = static_cast<std::size_t>(
          std::max_element(snake_sums.begin(), snake_sums.end()) - snake_sums.begin());
    }
  }
  score += weights.snake * (snake_sums[snake_choice] / kSnakeNormalization);

  if (max_exponent > 0) {
    if ((top || bottom) && (left || right)) {
      score += weights.corner * static_cast<double>(empty_cells) / kCellCount;
    }
    const int row_distance = std::min(max_row, core::kBoardSize - 1 - max_row);
    const int col_distance = std::min(max_col, core::kBoardSize - 1 - max_col);
    score += weights.corner_control * CornerControlFactor(row_distance + col_distance);
  }
  return score;
}

}  // namespace

double EvaluateStrongBoard(const core::Board& board) noexcept {
  return EvaluateWithWeights(board, kStochasticWeights);
}

double EvaluateAdversarialBoard(const core::Board& board) noexcept {
  return EvaluateWithWeights(board, kAdversarialWeights);
}

}  // namespace ai2048::ai
