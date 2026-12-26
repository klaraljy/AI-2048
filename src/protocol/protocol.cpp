#include "protocol/protocol.h"

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <string_view>

#include "core/board.h"
#include "core/ruleset.h"

namespace ai2048::protocol {
// JSON/UTF-8 byte patterns and decimal/hex bases are protocol constants; spelling them as
// bit-shift or code-point literals is clearer than introducing dozens of one-use names.
// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers)
namespace {

constexpr int kNibbleBits = 4;
constexpr std::uint64_t kDecimalBase = 10;
constexpr std::uint32_t kSurrogateMin = 0xD800U;
constexpr std::uint32_t kSurrogateMax = 0xDFFFU;

void SetError(std::string* error, const std::string& message) {
  if (error != nullptr) {
    *error = message;
  }
}

int HexValue(char character) noexcept {
  if (character >= '0' && character <= '9') {
    return character - '0';
  }
  if (character >= 'a' && character <= 'f') {
    return character - 'a' + 10;
  }
  if (character >= 'A' && character <= 'F') {
    return character - 'A' + 10;
  }
  return -1;
}

void AppendUtf8(std::string& output, std::uint32_t code_point) {
  if (code_point <= 0x7FU) {
    output.push_back(static_cast<char>(code_point));
  } else if (code_point <= 0x7FFU) {
    output.push_back(static_cast<char>(0xC0U | (code_point >> 6U)));
    output.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
  } else if (code_point <= 0xFFFFU) {
    output.push_back(static_cast<char>(0xE0U | (code_point >> 12U)));
    output.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3FU)));
    output.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
  } else {
    output.push_back(static_cast<char>(0xF0U | (code_point >> 18U)));
    output.push_back(static_cast<char>(0x80U | ((code_point >> 12U) & 0x3FU)));
    output.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3FU)));
    output.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
  }
}

class Parser {
 public:
  explicit Parser(std::string_view text) : text_(text) {}

  [[nodiscard]] std::optional<Request> Parse() {
    SkipWhitespace();
    if (!Consume('{')) {
      Fail("expected a JSON object");
      return std::nullopt;
    }
    Request request;
    SkipWhitespace();
    if (Consume('}')) {
      Fail("missing id/op");
      return std::nullopt;
    }
    while (true) {
      SkipWhitespace();
      auto key = ParseString();
      if (!key.has_value() || !Consume(':')) {
        Fail("expected object key and ':'");
        return std::nullopt;
      }
      SkipWhitespace();
      if (*key == "id") {
        auto id = ParseUnsigned();
        if (!id.has_value()) {
          return std::nullopt;
        }
        request.id = *id;
      } else if (*key == "op") {
        auto op = ParseString();
        if (!op.has_value()) {
          return std::nullopt;
        }
        request.op = *op;
      } else if (*key == "payload") {
        if (!Consume('{')) {
          Fail("payload must be an object");
          return std::nullopt;
        }
        if (!ParsePayload(&request.payload)) {
          return std::nullopt;
        }
      } else if (!SkipValue()) {
        return std::nullopt;
      }
      SkipWhitespace();
      if (Consume('}')) {
        break;
      }
      if (!Consume(',')) {
        Fail("expected ',' or '}'");
        return std::nullopt;
      }
    }
    SkipWhitespace();
    if (position_ != text_.size()) {
      Fail("trailing characters after JSON object");
      return std::nullopt;
    }
    if (request.op.empty()) {
      Fail("missing op");
      return std::nullopt;
    }
    return request;
  }

 private:
  void Fail(const std::string& message) {
    if (error_.empty()) {
      error_ = message + " at offset " + std::to_string(position_);
    }
  }
  void SkipWhitespace() {
    while (position_ < text_.size() &&
           std::isspace(static_cast<unsigned char>(text_[position_])) != 0) {
      ++position_;
    }
  }
  [[nodiscard]] bool Consume(char expected) {
    SkipWhitespace();
    if (position_ < text_.size() && text_[position_] == expected) {
      ++position_;
      return true;
    }
    return false;
  }
  [[nodiscard]] std::optional<std::string> ParseString() {
    if (!Consume('"')) {
      Fail("expected string");
      return std::nullopt;
    }
    std::string result;
    while (position_ < text_.size()) {
      const char character = text_[position_++];
      if (character == '"') {
        return result;
      }
      if (character == '\\') {
        if (position_ >= text_.size()) {
          Fail("unterminated escape");
          return std::nullopt;
        }
        const char escape = text_[position_++];
        switch (escape) {
          case '"':
          case '\\':
          case '/':
            result.push_back(escape);
            break;
          case 'b':
            result.push_back('\b');
            break;
          case 'f':
            result.push_back('\f');
            break;
          case 'n':
            result.push_back('\n');
            break;
          case 'r':
            result.push_back('\r');
            break;
          case 't':
            result.push_back('\t');
            break;
          case 'u': {
            if (position_ + kNibbleBits > text_.size()) {
              Fail("short unicode escape");
              return std::nullopt;
            }
            std::uint32_t code_point = 0;
            for (int index = 0; index < kNibbleBits; ++index) {
              const int value = HexValue(text_[position_++]);
              if (value < 0) {
                Fail("bad unicode escape");
                return std::nullopt;
              }
              code_point = (code_point << 4U) | static_cast<std::uint32_t>(value);
            }
            if (code_point >= kSurrogateMin && code_point <= kSurrogateMax) {
              Fail("surrogate escape unsupported");
              return std::nullopt;
            }
            AppendUtf8(result, code_point);
            break;
          }
          default:
            Fail("bad string escape");
            return std::nullopt;
        }
      } else {
        result.push_back(character);
      }
    }
    Fail("unterminated string");
    return std::nullopt;
  }
  [[nodiscard]] std::optional<std::uint64_t> ParseUnsigned() {
    SkipWhitespace();
    const std::size_t start = position_;
    std::uint64_t value = 0;
    while (position_ < text_.size() && text_[position_] >= '0' && text_[position_] <= '9') {
      const auto digit = static_cast<std::uint64_t>(text_[position_] - '0');
      if (value > (std::numeric_limits<std::uint64_t>::max() - digit) / kDecimalBase) {
        Fail("number too large");
        return std::nullopt;
      }
      value = value * kDecimalBase + digit;
      ++position_;
    }
    if (position_ == start) {
      Fail("expected unsigned integer");
      return std::nullopt;
    }
    return value;
  }
  [[nodiscard]] bool ParsePayload(std::map<std::string, std::string>* payload) {
    SkipWhitespace();
    if (Consume('}')) {
      return true;
    }
    while (true) {
      SkipWhitespace();
      auto key = ParseString();
      if (!key.has_value() || !Consume(':')) {
        Fail("bad payload key");
        return false;
      }
      SkipWhitespace();
      if (position_ >= text_.size()) {
        Fail("missing payload value");
        return false;
      }
      const char first = text_[position_];
      if (first == '"') {
        auto value = ParseString();
        if (!value.has_value()) {
          return false;
        }
        (*payload)[*key] = *value;
      } else if (first == 't' || first == 'f' || first == 'n' || first == '-' ||
                 (first >= '0' && first <= '9')) {
        const std::size_t start = position_;
        if (!SkipScalar()) {
          return false;
        }
        (*payload)[*key] = std::string(text_.substr(start, position_ - start));
      } else {
        Fail("payload values must be scalars");
        return false;
      }
      SkipWhitespace();
      if (Consume('}')) {
        return true;
      }
      if (!Consume(',')) {
        Fail("expected ',' or '}' in payload");
        return false;
      }
    }
  }
  [[nodiscard]] bool SkipScalar() {
    const std::size_t start = position_;
    while (position_ < text_.size()) {
      const char character = text_[position_];
      if (character == ',' || character == '}' || character == ']' ||
          std::isspace(static_cast<unsigned char>(character)) != 0) {
        break;
      }
      ++position_;
    }
    if (position_ == start) {
      Fail("expected scalar");
      return false;
    }
    return true;
  }
  [[nodiscard]] bool SkipValue() {
    SkipWhitespace();
    if (position_ >= text_.size()) {
      Fail("missing value");
      return false;
    }
    const char first = text_[position_];
    if (first == '"') {
      return ParseString().has_value();
    }
    if (first == '{' || first == '[') {
      const char open = first;
      const char close = open == '{' ? '}' : ']';
      ++position_;
      SkipWhitespace();
      if (Consume(close)) {
        return true;
      }
      while (true) {
        if (open == '{') {
          if (!ParseString().has_value() || !Consume(':')) {
            Fail("bad embedded object");
            return false;
          }
        }
        if (!SkipValue()) {
          return false;
        }
        SkipWhitespace();
        if (Consume(close)) {
          return true;
        }
        if (!Consume(',')) {
          Fail("expected ',' in embedded value");
          return false;
        }
      }
    }
    return SkipScalar();
  }

  std::string_view text_;
  std::size_t position_ = 0;
  std::string error_;

 public:
  [[nodiscard]] const std::string& error() const noexcept { return error_; }
};

void AppendEscaped(std::string& output, std::string_view value) {
  output.push_back('"');
  for (const char character : value) {
    switch (character) {
      case '"':
        output += "\\\"";
        break;
      case '\\':
        output += "\\\\";
        break;
      case '\n':
        output += "\\n";
        break;
      case '\r':
        output += "\\r";
        break;
      case '\t':
        output += "\\t";
        break;
      default:
        output.push_back(character);
        break;
    }
  }
  output.push_back('"');
}

}  // namespace

std::optional<Request> ParseRequest(std::string_view text, std::string* error) {
  Parser parser(text);
  auto request = parser.Parse();
  if (!request.has_value()) {
    SetError(error, parser.error().empty() ? "invalid JSON request" : parser.error());
  }
  return request;
}

std::string SnapshotJson(const core::GameSnapshot& snapshot, bool can_undo) {
  std::string output = "{\"board\":[";
  for (std::size_t index = 0; index < snapshot.board.size(); ++index) {
    if (index != 0U) {
      output.push_back(',');
    }
    output += std::to_string(snapshot.board[index]);
  }
  output += "],\"score\":" + std::to_string(snapshot.score);
  output += ",\"step_count\":" + std::to_string(snapshot.step_count);
  output += ",\"state_seq\":" + std::to_string(snapshot.state_seq);
  output += ",\"ruleset\":";
  AppendEscaped(output, core::RulesetName(snapshot.ruleset));
  output += ",\"game_over\":";
  output += snapshot.game_over ? "true" : "false";
  output += ",\"can_undo\":";
  output += can_undo ? "true" : "false";
  output +=
      ",\"max_tile\":" + std::to_string(core::ExponentToValue(core::MaxExponent(snapshot.board)));
  output += ",\"legal_directions\":[";
  bool first = true;
  for (std::size_t index = 0; index < snapshot.legal_directions.size(); ++index) {
    if (!snapshot.legal_directions[index]) {
      continue;
    }
    if (!first) {
      output.push_back(',');
    }
    first = false;
    AppendEscaped(output, core::DirectionName(static_cast<core::Direction>(index)));
  }
  output += "]}";
  return output;
}

std::string OkResponse(std::uint64_t id, std::string_view result_json) {
  return "{\"id\":" + std::to_string(id) + ",\"ok\":true,\"result\":" + std::string(result_json) +
         "}";
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
std::string ErrorResponse(std::uint64_t id, std::string_view code, std::string_view message) {
  std::string output = "{\"id\":" + std::to_string(id) + ",\"ok\":false,\"error\":{\"code\":";
  AppendEscaped(output, code);
  output += ",\"message\":";
  AppendEscaped(output, message);
  output += "}}";
  return output;
}

// NOLINTEND(cppcoreguidelines-avoid-magic-numbers)
}  // namespace ai2048::protocol
