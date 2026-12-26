#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
// clang-format off
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>
// clang-format on
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "ai/adversarial_advisor.h"
#include "ai/adversarial_spawner.h"
#include "ai/policy_expectimax_advisor.h"
#include "ai/tdl2048_advisor.h"
#include "core/game.h"
#include "core/ruleset.h"
#include "protocol/protocol.h"

namespace ai = ai2048::ai;
namespace core = ai2048::core;
namespace protocol = ai2048::protocol;

namespace {

// Winsock, WebSocket, HTTP and UTF-8 wire values are fixed by their protocols; naming every
// byte mask separately would obscure the framing code rather than document it.
// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers)

constexpr std::uint16_t kDefaultPort = 47800;
constexpr std::size_t kMaxHttpHeader = 16384;
constexpr std::size_t kMaxWebSocketPayload = 1048576;
constexpr std::size_t kWebSocketHeaderBytes = 2;
constexpr std::size_t kWebSocketExtended16Bytes = 2;
constexpr std::size_t kWebSocketExtended64Bytes = 8;
constexpr std::size_t kWebSocketMaskBytes = 4;
constexpr std::size_t kMaxSendChunkBytes = 0x7FFFFFFFU;
constexpr std::uint8_t kWebSocketMaskBit = 0x80;
constexpr std::uint8_t kWebSocketFinBit = 0x80;
constexpr std::uint8_t kWebSocketOpcodeMask = 0x0F;
constexpr std::uint8_t kWebSocketText = 0x1;
constexpr std::uint8_t kWebSocketClose = 0x8;
constexpr std::uint8_t kWebSocketPing = 0x9;
constexpr std::uint8_t kWebSocketPong = 0xA;
constexpr std::uint8_t kWebSocketLengthMask = 0x7F;
constexpr std::uint8_t kWebSocketLength16 = 126;
constexpr std::uint8_t kWebSocketLength64 = 127;
constexpr int kSocketBacklog = 8;
constexpr std::int64_t kTdlDepthNormal = 2;
constexpr std::int64_t kTdlDepthStrong = 4;
constexpr int kPolicyDepthStrong = 2;
constexpr int kPolicyDepthNormal = 1;
constexpr std::uint32_t kSha1DigestBytes = 20;
constexpr std::uint32_t kWebSocketGuidShift = 8;

void SetError(std::string* error, const std::string& message) {
  if (error != nullptr) {
    *error = message;
  }
}

#if defined(_WIN32)

struct AlgorithmHandle {
  BCRYPT_ALG_HANDLE value = nullptr;
  AlgorithmHandle() = default;
  AlgorithmHandle(const AlgorithmHandle&) = delete;
  AlgorithmHandle& operator=(const AlgorithmHandle&) = delete;
  AlgorithmHandle(AlgorithmHandle&&) = delete;
  AlgorithmHandle& operator=(AlgorithmHandle&&) = delete;
  ~AlgorithmHandle() {
    if (value != nullptr) {
      static_cast<void>(BCryptCloseAlgorithmProvider(value, 0));
    }
  }
};

struct HashHandle {
  BCRYPT_HASH_HANDLE value = nullptr;
  HashHandle() = default;
  HashHandle(const HashHandle&) = delete;
  HashHandle& operator=(const HashHandle&) = delete;
  HashHandle(HashHandle&&) = delete;
  HashHandle& operator=(HashHandle&&) = delete;
  ~HashHandle() {
    if (value != nullptr) {
      static_cast<void>(BCryptDestroyHash(value));
    }
  }
};

void CheckCryptoStatus(NTSTATUS status, std::string* error) {
  if (status < 0) {
    SetError(error, "Windows BCrypt SHA1 failed");
  }
}

std::string EncodeBase64(std::string_view input) {
  constexpr std::string_view kAlphabet =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string output;
  output.reserve((input.size() + 2U) / 3U * 4U);
  std::size_t index = 0;
  while (index + 3U <= input.size()) {
    const std::uint32_t a = static_cast<unsigned char>(input[index]);
    const std::uint32_t b = static_cast<unsigned char>(input[index + 1U]);
    const std::uint32_t c = static_cast<unsigned char>(input[index + 2U]);
    const std::uint32_t packed = (a << 16U) | (b << 8U) | c;
    output.push_back(kAlphabet[(packed >> 18U) & 0x3FU]);
    output.push_back(kAlphabet[(packed >> 12U) & 0x3FU]);
    output.push_back(kAlphabet[(packed >> 6U) & 0x3FU]);
    output.push_back(kAlphabet[packed & 0x3FU]);
    index += 3U;
  }
  const std::size_t remaining = input.size() - index;
  if (remaining == 1U) {
    const std::uint32_t a = static_cast<unsigned char>(input[index]);
    output.push_back(kAlphabet[(a >> 2U) & 0x3FU]);
    output.push_back(kAlphabet[(a << 4U) & 0x3FU]);
    output.push_back('=');
    output.push_back('=');
  } else if (remaining == 2U) {
    const std::uint32_t a = static_cast<unsigned char>(input[index]);
    const std::uint32_t b = static_cast<unsigned char>(input[index + 1U]);
    output.push_back(kAlphabet[(a >> 2U) & 0x3FU]);
    output.push_back(kAlphabet[((a << 4U) | (b >> 4U)) & 0x3FU]);
    output.push_back(kAlphabet[(b << 2U) & 0x3FU]);
    output.push_back('=');
  }
  return output;
}

std::string Sha1Binary(std::string_view data, std::string* error) {
  AlgorithmHandle algorithm;
  CheckCryptoStatus(
      BCryptOpenAlgorithmProvider(&algorithm.value, BCRYPT_SHA1_ALGORITHM, nullptr, 0), error);
  if (algorithm.value == nullptr) {
    return {};
  }
  DWORD object_length = 0;
  DWORD property_size = 0;
  CheckCryptoStatus(BCryptGetProperty(algorithm.value, BCRYPT_OBJECT_LENGTH,
                                      reinterpret_cast<PUCHAR>(&object_length),  // NOLINT
                                      sizeof(object_length), &property_size, 0),
                    error);
  std::vector<unsigned char> object(object_length);
  HashHandle hash;
  CheckCryptoStatus(
      BCryptCreateHash(algorithm.value, &hash.value, object.data(), object_length, nullptr, 0, 0),
      error);
  if (hash.value == nullptr) {
    return {};
  }
  std::vector<unsigned char> bytes(data.begin(), data.end());
  CheckCryptoStatus(BCryptHashData(hash.value, bytes.data(), static_cast<ULONG>(bytes.size()), 0),
                    error);
  std::array<unsigned char, kSha1DigestBytes> digest{};
  CheckCryptoStatus(BCryptFinishHash(hash.value, digest.data(), kSha1DigestBytes, 0), error);
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  return std::string(reinterpret_cast<const char*>(digest.data()), digest.size());
}

bool SendAll(SOCKET socket, std::string_view data) {
  std::size_t offset = 0;
  while (offset < data.size()) {
    const std::string_view remaining = data.substr(offset);
    const int chunk = static_cast<int>(std::min(remaining.size(), kMaxSendChunkBytes));
    // NOLINTNEXTLINE(bugprone-suspicious-stringview-data-usage)
    const int sent = send(socket, remaining.data(), chunk, 0);
    if (sent <= 0) {
      return false;
    }
    offset += static_cast<std::size_t>(sent);
  }
  return true;
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
[[nodiscard]] std::optional<std::string> ReadExact(SOCKET socket, std::size_t length) {
  std::string result;
  result.reserve(length);
  while (result.size() < length) {
    std::array<char, 4096> buffer{};
    const std::size_t wanted = std::min(length - result.size(), buffer.size());
    const int received = recv(socket, buffer.data(), static_cast<int>(wanted), 0);
    if (received <= 0) {
      return std::nullopt;
    }
    result.append(buffer.data(), static_cast<std::size_t>(received));
  }
  return result;
}

[[nodiscard]] std::optional<std::string> ReadHttpHeader(SOCKET socket) {
  std::string header;
  while (header.size() < kMaxHttpHeader) {
    std::array<char, 1> byte{};
    const int received = recv(socket, byte.data(), 1, 0);
    if (received <= 0) {
      return std::nullopt;
    }
    header.push_back(byte[0]);
    if (header.size() >= 4U && header.substr(header.size() - 4U) == "\r\n\r\n") {
      return header;
    }
  }
  return std::nullopt;
}

[[nodiscard]] std::string ToLower(std::string value) {
  std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
    return static_cast<char>(std::tolower(character));
  });
  return value;
}

[[nodiscard]] std::string HeaderValue(const std::string& header, std::string_view name) {
  const std::string lower = ToLower(header);
  const std::string needle = ToLower(std::string(name)) + ":";
  const std::size_t position = lower.find(needle);
  if (position == std::string::npos) {
    return {};
  }
  std::size_t start = position + needle.size();
  while (start < header.size() && (header[start] == ' ' || header[start] == '\t')) {
    ++start;
  }
  std::size_t end = start;
  while (end < header.size() && header[end] != '\r' && header[end] != '\n') {
    ++end;
  }
  return header.substr(start, end - start);
}

[[nodiscard]] std::string MakeWebSocketAccept(const std::string& key, std::string* error) {
  constexpr std::string_view kMagic = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
  const std::string digest = Sha1Binary(key + std::string(kMagic), error);
  if (digest.empty()) {
    return {};
  }
  return EncodeBase64(digest);
}

void CloseSocket(SOCKET socket) {
  if (socket != INVALID_SOCKET) {
    shutdown(socket, SD_BOTH);
    closesocket(socket);
  }
}

[[nodiscard]] std::string MakeWebSocketFrame(std::uint8_t opcode, std::string_view payload) {
  std::string frame;
  frame.reserve(payload.size() + 10U);
  frame.push_back(static_cast<char>(kWebSocketFinBit | opcode));
  if (payload.size() <= 125U) {
    frame.push_back(static_cast<char>(payload.size()));
  } else if (payload.size() <= 65535U) {
    frame.push_back(static_cast<char>(kWebSocketLength16));
    const auto length16 = static_cast<std::uint16_t>(payload.size());
    frame.push_back(static_cast<char>((length16 >> kWebSocketGuidShift) & 0xFFU));
    frame.push_back(static_cast<char>(length16 & 0xFFU));
  } else {
    frame.push_back(static_cast<char>(kWebSocketLength64));
    for (int shift = 56; shift >= 0; shift -= 8) {
      frame.push_back(static_cast<char>((payload.size() >> shift) & 0xFFU));
    }
  }
  frame.append(payload);
  return frame;
}

struct WebSocketFrame {
  std::uint8_t opcode = 0;
  std::string payload;
};

[[nodiscard]] std::optional<WebSocketFrame> ReadWebSocketFrame(SOCKET socket, std::string* error) {
  const auto header_bytes = ReadExact(socket, kWebSocketHeaderBytes);
  if (!header_bytes.has_value()) {
    SetError(error, "connection closed while reading WebSocket header");
    return std::nullopt;
  }
  const auto first = static_cast<std::uint8_t>((*header_bytes)[0]);
  const auto second = static_cast<std::uint8_t>((*header_bytes)[1]);
  if ((first & kWebSocketFinBit) == 0U) {
    SetError(error, "fragmented WebSocket messages are not supported");
    return std::nullopt;
  }
  if ((second & kWebSocketMaskBit) == 0U) {
    SetError(error, "client WebSocket frame is not masked");
    return std::nullopt;
  }
  std::size_t payload_length = static_cast<std::size_t>(second & kWebSocketLengthMask);
  if (payload_length == kWebSocketLength16) {
    const auto extended = ReadExact(socket, kWebSocketExtended16Bytes);
    if (!extended.has_value()) {
      return std::nullopt;
    }
    const auto high = static_cast<std::size_t>(static_cast<unsigned char>((*extended)[0]));
    const auto low = static_cast<std::size_t>(static_cast<unsigned char>((*extended)[1]));
    payload_length = (high << kWebSocketGuidShift) | low;
  } else if (payload_length == kWebSocketLength64) {
    const auto extended = ReadExact(socket, kWebSocketExtended64Bytes);
    if (!extended.has_value()) {
      return std::nullopt;
    }
    std::uint64_t length64 = 0;
    for (const char byte : *extended) {
      length64 = (length64 << kWebSocketGuidShift) | static_cast<unsigned char>(byte);
    }
    if (length64 > kMaxWebSocketPayload) {
      SetError(error, "WebSocket payload too large");
      return std::nullopt;
    }
    payload_length = static_cast<std::size_t>(length64);
  }
  if (payload_length > kMaxWebSocketPayload) {
    SetError(error, "WebSocket payload too large");
    return std::nullopt;
  }
  const auto mask = ReadExact(socket, kWebSocketMaskBytes);
  const auto payload = ReadExact(socket, payload_length);
  if (!mask.has_value() || !payload.has_value()) {
    return std::nullopt;
  }
  std::string decoded = *payload;
  for (std::size_t index = 0; index < decoded.size(); ++index) {
    decoded[index] = static_cast<char>(static_cast<unsigned char>(decoded[index]) ^
                                       static_cast<unsigned char>((*mask)[index % mask->size()]));
  }
  return WebSocketFrame{static_cast<std::uint8_t>(first & kWebSocketOpcodeMask), decoded};
}

struct Connection : std::enable_shared_from_this<Connection> {
  explicit Connection(SOCKET socket_value) : socket(socket_value) {}
  Connection(const Connection&) = delete;
  Connection& operator=(const Connection&) = delete;
  Connection(Connection&&) = delete;
  Connection& operator=(Connection&&) = delete;
  ~Connection() { Close(); }

  bool SendText(std::string_view text) {
    const std::string frame = MakeWebSocketFrame(kWebSocketText, text);
    const std::lock_guard<std::mutex> lock(send_mutex);
    if (!open) {
      return false;
    }
    return SendAll(socket, frame);
  }

  bool SendControl(std::uint8_t opcode, std::string_view payload) {
    const std::string frame = MakeWebSocketFrame(opcode, payload);
    const std::lock_guard<std::mutex> lock(send_mutex);
    if (!open) {
      return false;
    }
    return SendAll(socket, frame);
  }

  void Close() {
    const std::lock_guard<std::mutex> lock(send_mutex);
    if (open) {
      open = false;
      CloseSocket(socket);
      socket = INVALID_SOCKET;
    }
  }

  SOCKET socket = INVALID_SOCKET;
  std::mutex send_mutex;
  bool open = true;
};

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
    if (value > (UINT64_MAX - digit) / 10U) {
      return std::nullopt;
    }
    value = value * 10U + digit;
  }
  return value;
}

[[nodiscard]] std::string GenerateSeed() {
  std::random_device device;
  const auto now = static_cast<std::uint64_t>(
      std::chrono::high_resolution_clock::now().time_since_epoch().count());
  return std::to_string(now ^ (static_cast<std::uint64_t>(device()) << 32U));
}

[[nodiscard]] std::string SnapshotResponse(const core::Game& game) {
  return "\"snapshot\":" + protocol::SnapshotJson(game.Snapshot(), game.undo_depth() > 0U);
}

struct AiJob {
  std::uint64_t id = 0;
  core::Board board{};
  core::RulesetId ruleset = core::RulesetId::kStdV1;
  std::string strength;
  std::uint64_t generation = 0;
  std::uint64_t state_seq = 0;
};

class Session {
 public:
  explicit Session(std::string weights_path)
      : weights_path_(std::move(weights_path)),
        hell_spawner_(std::make_unique<ai::AdversarialSpawner>()) {}

  [[nodiscard]] std::string Handle(const protocol::Request& request) {
    const std::lock_guard<std::mutex> lock(mutex_);
    return HandleLocked(request);
  }

  [[nodiscard]] std::optional<AiJob> PrepareAi(const protocol::Request& request,
                                               std::string* error) {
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
    if (strength != "normal" && strength != "strong") {
      SetError(error, "strength must be normal or strong");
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

  [[nodiscard]] bool IsCurrent(std::uint64_t generation) {
    const std::lock_guard<std::mutex> lock(mutex_);
    return generation == generation_;
  }

  [[nodiscard]] std::string WeightsPathCopy() {
    const std::lock_guard<std::mutex> lock(mutex_);
    return weights_path_;
  }

 private:
  [[nodiscard]] std::string HandleLocked(const protocol::Request& request) {
    if (request.op == "new_game") {
      return NewGame(request);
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
      std::string result = "{\"undone\":" + std::string(undone ? "true" : "false") + "," +
                           SnapshotResponse(*game_) + "}";
      return protocol::OkResponse(request.id, result);
    }
    return protocol::ErrorResponse(request.id, "unknown_op", "unknown operation");
  }

  [[nodiscard]] std::string NewGame(const protocol::Request& request) {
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
    auto game = core::Game::New(
        *ruleset, *seed, *ruleset == core::RulesetId::kHellV1 ? hell_spawner_.get() : nullptr);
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

  [[nodiscard]] std::string Move(const protocol::Request& request) {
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
    const core::MoveOutcome outcome = game_.value().ApplyMove(direction.value());
    if (outcome.move.moved) {
      ++generation_;
    }
    std::string result = "{\"moved\":" + std::string(outcome.move.moved ? "true" : "false");
    result += ",\"score_gained\":" + std::to_string(outcome.move.score_gained) + ",";
    result += SnapshotResponse(game_.value());
    result += "}";
    return protocol::OkResponse(request.id, result);
  }

  std::mutex mutex_;
  std::optional<core::Game> game_;
  std::string weights_path_;
  std::unique_ptr<ai::AdversarialSpawner> hell_spawner_;
  std::uint64_t generation_ = 0;
};

struct AiReply {
  bool ok = false;
  std::string result_or_message;
  std::string code = "ai_error";
};

[[nodiscard]] AiReply ComputeAi(const AiJob& job, const std::string& weights_path) {
  std::string error;
  std::optional<core::Direction> direction;
  std::string label;
  if (job.ruleset == core::RulesetId::kStdV1) {
    const int depth = job.strength == "strong" ? static_cast<int>(kTdlDepthStrong)
                                               : static_cast<int>(kTdlDepthNormal);
    label = "tdl2048+" + std::to_string(depth) + "p";
    auto advisor = ai::Tdl2048Advisor::Create(weights_path, depth, &error);
    if (!advisor.has_value()) {
      return {false, error.empty() ? "TDL2048+ unavailable (pass --weights)" : error,
              "ai_unavailable"};
    }
    direction = advisor->Suggest(job.board);
  } else if (job.ruleset == core::RulesetId::kHellV1) {
    const int depth = job.strength == "strong" ? kPolicyDepthStrong : kPolicyDepthNormal;
    label = "adversarial-minimax-" + std::to_string(depth);
    auto advisor = ai::AdversarialAdvisor::Create(depth, &error);
    if (!advisor.has_value()) {
      return {false, error, "ai_error"};
    }
    direction = advisor->Suggest(job.board);
  } else {
    const int depth = job.strength == "strong" ? kPolicyDepthStrong : kPolicyDepthNormal;
    label = "policy-expectimax-" + std::to_string(depth);
    auto advisor = ai::PolicyExpectimaxAdvisor::Create(job.ruleset, depth, &error);
    if (!advisor.has_value()) {
      return {false, error, "ai_error"};
    }
    direction = advisor->Suggest(job.board);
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

void StartAiWorker(std::shared_ptr<Connection> connection, std::shared_ptr<Session> session,
                   AiJob job) {
  const std::string weights_path = session->WeightsPathCopy();
  std::thread([connection = std::move(connection), session = std::move(session),
               job = std::move(job), weights_path]() {
    AiReply reply = ComputeAi(job, weights_path);
    if (!session->IsCurrent(job.generation)) {
      connection->SendText(protocol::ErrorResponse(
          job.id, "stale_ai", "AI result was cancelled because the game state changed"));
      return;
    }
    if (reply.ok) {
      connection->SendText(protocol::OkResponse(job.id, reply.result_or_message));
    } else {
      connection->SendText(protocol::ErrorResponse(job.id, reply.code, reply.result_or_message));
    }
  }).detach();
}

[[nodiscard]] std::string MimeTypeForPath(const std::filesystem::path& path) {
  const std::string extension = path.extension().string();
  if (extension == ".html") {
    return "text/html; charset=utf-8";
  }
  if (extension == ".css") {
    return "text/css; charset=utf-8";
  }
  if (extension == ".js") {
    return "text/javascript; charset=utf-8";
  }
  if (extension == ".json") {
    return "application/json";
  }
  if (extension == ".svg") {
    return "image/svg+xml";
  }
  if (extension == ".ico") {
    return "image/x-icon";
  }
  return "application/octet-stream";
}

[[nodiscard]] std::string HttpError(int status, std::string_view reason) {
  return "HTTP/1.1 " + std::to_string(status) + " " + std::string(reason) +
         "\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
}

void ServeStaticFile(SOCKET socket, const std::filesystem::path& web_root,
                     const std::string& target) {
  std::string relative = target;
  const std::size_t query = relative.find('?');
  if (query != std::string::npos) {
    relative.resize(query);
  }
  if (relative.empty() || relative == "/") {
    relative = "/index.html";
  }
  if (relative.find("..") != std::string::npos) {
    static_cast<void>(SendAll(socket, HttpError(403, "Forbidden")));
    return;
  }
  while (!relative.empty() && relative.front() == '/') {
    relative.erase(relative.begin());
  }
  const std::filesystem::path root = std::filesystem::weakly_canonical(web_root);
  const std::filesystem::path file = std::filesystem::weakly_canonical(web_root / relative);
  const std::string root_text = root.string();
  const std::string file_text = file.string();
  if (file_text.compare(0U, root_text.size(), root_text) != 0) {
    static_cast<void>(SendAll(socket, HttpError(403, "Forbidden")));
    return;
  }
  std::ifstream input(file, std::ios::binary);
  if (!input) {
    static_cast<void>(SendAll(socket, HttpError(404, "Not Found")));
    return;
  }
  const std::string body((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
  std::string response = "HTTP/1.1 200 OK\r\nContent-Type: " + MimeTypeForPath(file) +
                         "\r\nContent-Length: " + std::to_string(body.size()) +
                         "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
  response += body;
  static_cast<void>(SendAll(socket, response));
}

void HandleConnection(SOCKET socket, const std::shared_ptr<Session>& session,
                      const std::filesystem::path& web_root) {
  const auto header = ReadHttpHeader(socket);
  if (!header.has_value()) {
    CloseSocket(socket);
    return;
  }
  const std::size_t line_end = header->find("\r\n");
  const std::string request_line = header->substr(0, line_end);
  const std::size_t first_space = request_line.find(' ');
  const std::size_t second_space = request_line.find(' ', first_space + 1U);
  if (first_space == std::string::npos || second_space == std::string::npos ||
      request_line.substr(0, first_space) != "GET") {
    static_cast<void>(SendAll(socket, HttpError(400, "Bad Request")));
    CloseSocket(socket);
    return;
  }
  const std::string target = request_line.substr(first_space + 1U, second_space - first_space - 1U);
  if (target == "/ws") {
    const std::string key = HeaderValue(*header, "Sec-WebSocket-Key");
    std::string error;
    if (key.empty()) {
      static_cast<void>(SendAll(socket, HttpError(400, "Bad Request")));
      CloseSocket(socket);
      return;
    }
    const std::string accept = MakeWebSocketAccept(key, &error);
    if (accept.empty()) {
      static_cast<void>(SendAll(socket, HttpError(500, "Internal Server Error")));
      CloseSocket(socket);
      return;
    }
    const std::string response =
        "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n"
        "Connection: Upgrade\r\nSec-WebSocket-Accept: " +
        accept + "\r\n\r\n";
    if (!SendAll(socket, response)) {
      CloseSocket(socket);
      return;
    }
    auto connection = std::make_shared<Connection>(socket);
    while (connection->open) {
      std::string frame_error;
      auto frame = ReadWebSocketFrame(socket, &frame_error);
      if (!frame.has_value()) {
        break;
      }
      if (frame->opcode == kWebSocketClose) {
        static_cast<void>(connection->SendControl(kWebSocketClose, frame->payload));
        break;
      }
      if (frame->opcode == kWebSocketPing) {
        static_cast<void>(connection->SendControl(kWebSocketPong, frame->payload));
        continue;
      }
      if (frame->opcode != kWebSocketText) {
        continue;
      }
      std::string parse_error;
      const auto request = protocol::ParseRequest(frame->payload, &parse_error);
      if (!request.has_value()) {
        connection->SendText(protocol::ErrorResponse(0, "bad_json", parse_error));
        continue;
      }
      if (request->op == "ai_move") {
        std::string ai_error;
        const auto job = session->PrepareAi(*request, &ai_error);
        if (!job.has_value()) {
          connection->SendText(protocol::ErrorResponse(request->id, "ai_error", ai_error));
        } else {
          StartAiWorker(connection, session, *job);
        }
        continue;
      }
      connection->SendText(session->Handle(*request));
    }
    connection->Close();
  } else {
    ServeStaticFile(socket, web_root, target);
    CloseSocket(socket);
  }
}

#endif  // defined(_WIN32)

void PrintUsage(std::ostream& output) {
  output << "Usage: ai2048-host [--port N] [--web-root DIR] [--weights FILE]\n";
  output << "  --port N       loopback port (default 47800)\n";
  output << "  --web-root DIR static UI directory (default web)\n";
  output << "  --weights FILE 4x6patt.w used by the standard TDL2048+ AI\n";
}

std::optional<std::uint16_t> ParsePort(std::string_view text) {
  if (text.empty()) {
    return std::nullopt;
  }
  unsigned long value = 0;
  try {
    std::size_t consumed = 0;
    value = std::stoul(std::string(text), &consumed, 10);
    if (consumed != text.size() || value == 0U || value > 65535U) {
      return std::nullopt;
    }
  } catch (const std::exception&) {
    return std::nullopt;
  }
  return static_cast<std::uint16_t>(value);
}

}  // namespace

int main(int argc, char** argv) {
#if defined(_WIN32)
  try {
    const std::span<char*> args(argv, static_cast<std::size_t>(argc));
    std::uint16_t port = kDefaultPort;
    std::filesystem::path web_root = "web";
    std::string weights_path;
    for (std::size_t index = 1U; index < args.size(); ++index) {
      const std::string flag = args[index];
      if (flag == "--help" || flag == "-h") {
        PrintUsage(std::cout);
        return 0;
      }
      if (flag == "--port" && index + 1U < args.size()) {
        const auto parsed = ParsePort(args[++index]);
        if (!parsed.has_value()) {
          std::cerr << "invalid port\n";
          return 2;
        }
        port = *parsed;
      } else if (flag == "--web-root" && index + 1U < args.size()) {
        web_root = args[++index];
      } else if (flag == "--weights" && index + 1U < args.size()) {
        weights_path = args[++index];
      } else {
        std::cerr << "unknown or incomplete option: " << flag << "\n";
        PrintUsage(std::cerr);
        return 2;
      }
    }

    WSADATA wsa_data{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
      std::cerr << "WSAStartup failed\n";
      return 1;
    }
    SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET) {
      std::cerr << "socket failed\n";
      WSACleanup();
      return 1;
    }
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
    if (bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 ||
        listen(listener, kSocketBacklog) != 0) {
      std::cerr << "could not bind/listen on 127.0.0.1:" << port << "\n";
      CloseSocket(listener);
      WSACleanup();
      return 1;
    }
    auto session = std::make_shared<Session>(weights_path);
    std::cout << "ai2048-host listening on http://127.0.0.1:" << port << "/\n" << std::flush;
    while (true) {
      SOCKET client = accept(listener, nullptr, nullptr);
      if (client == INVALID_SOCKET) {
        continue;
      }
      std::thread([client, session, web_root]() {
        HandleConnection(client, session, web_root);
      }).detach();
    }
  } catch (const std::exception& error) {
    std::cerr << "host error: " << error.what() << "\n";
    return 1;
  }
#else
  (void)argc;
  (void)argv;
  std::cerr << "ai2048-host currently targets Windows Winsock\n";
  return 1;
#endif
}

// NOLINTEND(cppcoreguidelines-avoid-magic-numbers)
