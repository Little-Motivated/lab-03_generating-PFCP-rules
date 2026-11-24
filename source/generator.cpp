#include "generator.hpp"
#include "input_data.hpp"

namespace pfcp
{

std::expected<void, std::string> PfcpRulesGenerator::run(input::pdu_session_info const&)
{
    // implement main logic here
}

std::expected<void, std::string> PfcpRulesGenerator::generatePdrs()
{
    // generate PDRs here
}

std::expected<void, std::string> PfcpRulesGenerator::generateFars()
{
    // generate FARs here
}

std::expected<void, std::string> PfcpRulesGenerator::generateQers()
{
    // generate QERs here
}

std::expected<void, std::string> PfcpRulesGenerator::generateUrrs()
{
    // generate URRs here
}

} // namespace pfcp
