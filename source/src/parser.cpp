#include "parser.hpp"
#include "generator.hpp"

namespace input
{

// create additional parse functions, if parse_pdu_session_info becomes too long

std::expected<pdu_session_info, std::string> parse_pdu_session_info(nlohmann::json const&)
{
    // parse received config here
}

} // namespace input