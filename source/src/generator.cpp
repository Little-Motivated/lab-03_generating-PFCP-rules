#include "generator.hpp"
#include "input_data.hpp"

namespace pfcp {

IdGenerator::IdGenerator() {
    curIds[rule_type_e::PDR] = 0;
    curIds[rule_type_e::FAR] = 0;
    curIds[rule_type_e::QER] = 0;
    curIds[rule_type_e::URR] = 0;
}

std::optional<uint8_t> IdGenerator::getId(std::string ruleId,
                                          rule_type_e ruleType) {  // string_view?
    if (ids.contains(ruleId)) {
        return ids[ruleId];
    }
    if (curIds[ruleType] + 1 == 0) {
        return std::nullopt;
    }
    ids[ruleId] = (++curIds[ruleType]);
    return ids[ruleId];
}

std::expected<void, std::string> PfcpRulesGenerator::run(input::pdu_session_info const &info) {
    const auto resQer = generateQers(info);
    if (!resQer.has_value()) {
        return std::unexpected("Unable to generate QER");
    }

    const auto resPdr = generatePdrs(info);
    if (!resPdr.has_value()) {
        return std::unexpected("Unable to generate PDR");
    }

    const auto resFar = generateFars(info);
    if (!resFar.has_value()) {
        return std::unexpected("Unable to generate FAR");
    }

    const auto resUrr = generateUrrs(info);
    if (!resUrr.has_value()) {
        return std::unexpected("Unable to generate URR");
    }
    return {};
}

std::expected<void, std::string>
PfcpRulesGenerator::generatePdrs(input::pdu_session_info const &info) {
    return {};
}

std::expected<void, std::string>
PfcpRulesGenerator::generateFars(input::pdu_session_info const &info) {
    auto ulId = id_generator.getId("far_ul", IdGenerator::rule_type_e::FAR);
    auto dlId = id_generator.getId("far_dl", IdGenerator::rule_type_e::FAR);
    if (!ulId.has_value() || !dlId.has_value()) {
        return std::unexpected("Can't generate FAR ID");
    }

    output::far farUl{};
    farUl.farId = ulId.value();
    farUl.destinationInterface = output::interface::CORE;
    farUl.applyAction = output::apply_action::FORW;

    output::far farDl{};
    farDl.farId = dlId.value();
    farDl.destinationInterface = output::interface::ACCESS;
    if (info.gnbInfo.has_value()) {
        farDl.remoteFTeid = info.gnbInfo.value();
        farDl.applyAction = output::apply_action::FORW;
    } else {
        farDl.applyAction = output::apply_action::DROP;
    }

    m_fars.push_back(farUl);
    m_fars.push_back(farDl);
    return {};
}

std::expected<void, std::string>
PfcpRulesGenerator::generateQers(input::pdu_session_info const &info) {
    output::qer defaultQer{};
    auto newId = id_generator.getId("sessAmbr", IdGenerator::rule_type_e::QER);
    if (!newId.has_value()) {
        return std::unexpected("Can't generate QER ID");
    }
    defaultQer.qerId = newId.value();
    if (info.sessRule.has_value()) {
        defaultQer.mbr = info.sessRule->authSessionAmbr.value_or(info.ueProfile.subscribedSessAmbr);
    } else {
        defaultQer.mbr = info.ueProfile.subscribedSessAmbr;
    }
    m_qers.push_back(defaultQer);

    for (const auto &flow : info.qosFlows) {
        output::qer qer{};
        newId = id_generator.getId(flow.qosId, IdGenerator::rule_type_e::QER);
        if (!newId.has_value()) {
            return std::unexpected("Can't generate QER ID");
        }
        qer.qerId = newId.value();
        qer.mbr = flow.mbr;
        qer.gbr = flow.gbr;
        qer.fiveQi = flow.fiveQi;
        qer.qfi = flow.qfi;
        m_qers.push_back(qer);
    }
    return {};
}

std::expected<void, std::string>
PfcpRulesGenerator::generateUrrs(input::pdu_session_info const &info) {
    // default???
    for (const auto &chg : info.chgInfos) {
        output::urr urr{};
        auto newId = id_generator.getId(chg.chgId, IdGenerator::rule_type_e::URR);
        if (!newId.has_value()) {
            return std::unexpected("Can't generate URR ID");
        }
        urr.urrId = newId.value();
        urr.measurmentMethod = output::measurment_method::VOLUME;
        if (chg.trigger == input::charging_info::trigger_e::QUOTA_EXHAUSTED) {
            urr.reportingTriggers = output::reporting_triggers::VOLQU;
        } else if (chg.trigger == input::charging_info::trigger_e::QUOTA_THRESHOLD) {
            urr.reportingTriggers = output::reporting_triggers::VOLTH;
        }
        urr.volumeQuota = chg.quota;
        urr.threshold = chg.threshold;

        m_urrs.push_back(urr);
    }
    return {};
}

}  // namespace pfcp
