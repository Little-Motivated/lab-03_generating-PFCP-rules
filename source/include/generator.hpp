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
public:
    enum class rule_type_e : uint8_t {
        PDR = 0,
        FAR,
        QER,
        URR,
    };
    IdGenerator();

    std::optional<uint8_t> getId(std::string ruleId, rule_type_e ruleType);

private:
    uint8_t curPdrId = 0;
    uint8_t curQerId = 0;
    uint8_t curFarId = 0;
    uint8_t curUrrId = 0;
    std::map<rule_type_e, uint8_t> curIds;
    std::map<std::string, uint8_t> ids;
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
    std::expected<void, std::string> generatePdrs(input::pdu_session_info const &info);
    std::expected<void, std::string> generateFars(input::pdu_session_info const &info);
    std::expected<void, std::string> generateQers(input::pdu_session_info const &info);
    std::expected<void, std::string> generateUrrs(input::pdu_session_info const &info);

    IdGenerator id_generator;
    std::vector<output::pdr> m_pdrs;
    std::vector<output::far> m_fars;
    std::vector<output::qer> m_qers;
    std::vector<output::urr> m_urrs;
};

}  // namespace pfcp
