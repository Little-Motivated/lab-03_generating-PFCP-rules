#pragma once

#include "input_data.hpp"

#include <fmt/color.h>
#include <fmt/core.h>
#include <nlohmann/json.hpp>

namespace input {

std::expected<pdu_session_info, std::string> parse_pdu_session_info(const nlohmann::json &json);

}  // namespace input
