#pragma once

#include "output_data.hpp"

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <vector>

namespace input {
struct pdu_session_info;
}

namespace pfcp {

// class can be modified (if needed) or deleted (if not needed at all)
class IdGenerator {
    enum class rule_type_e : uint8_t {
        PDR = 0,
        FAR,
        QER,
        URR,
    };

public:
    IdGenerator() = default;

    std::optional<uint8_t> getId(std::string_view ruleId, rule_type_e ruleType);

private:
    // some fields to process logic
};

class PfcpRulesGenerator {
public:
    PfcpRulesGenerator() = default;

    std::expected<void, std::string> run(input::pdu_session_info const &);

    std::vector<output::pdr> const &getPdrs() const {
        return m_pdrs;
    }

    std::vector<output::far> const &getFars() const {
        return m_fars;
    }

    std::vector<output::qer> const &getQers() const {
        return m_qers;
    }

    std::vector<output::urr> const &getUrrs() const {
        return m_urrs;
    }

private:
    std::expected<void, std::string> generatePdrs();
    std::expected<void, std::string> generateFars();
    std::expected<void, std::string> generateQers();
    std::expected<void, std::string> generateUrrs();

    std::vector<output::pdr> m_pdrs;
    std::vector<output::far> m_fars;
    std::vector<output::qer> m_qers;
    std::vector<output::urr> m_urrs;
};

}  // namespace pfcp
