#ifndef AI2048_PROTOCOL_PROTOCOL_H_
#define AI2048_PROTOCOL_PROTOCOL_H_

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>

#include "core/game.h"

namespace ai2048::protocol {

struct Request {
  std::uint64_t id = 0;
  std::string op;
  std::map<std::string, std::string> payload;
};

[[nodiscard]] std::optional<Request> ParseRequest(std::string_view text, std::string* error);
[[nodiscard]] std::string SnapshotJson(const core::GameSnapshot& snapshot, bool can_undo);
[[nodiscard]] std::string OkResponse(std::uint64_t id, std::string_view result_json);
[[nodiscard]] std::string ErrorResponse(std::uint64_t id, std::string_view code,
                                        std::string_view message);

}  // namespace ai2048::protocol

#endif  // AI2048_PROTOCOL_PROTOCOL_H_
