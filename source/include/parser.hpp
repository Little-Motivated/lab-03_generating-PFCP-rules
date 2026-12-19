#pragma once

#include "input_data.hpp"

#include <nlohmann/json.hpp>

namespace input {

std::expected<pdu_session_info, std::string> parse_pdu_session_info(nlohmann::json const &json);

}  // namespace input
