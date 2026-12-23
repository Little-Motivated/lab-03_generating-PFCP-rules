#include "generator.hpp"
#include "input_data.hpp"

#include <iostream>

namespace pfcp {

IdGenerator::IdGenerator() {
    curIds[rule_type_e::PDR] = 0;
    curIds[rule_type_e::FAR] = 0;
    curIds[rule_type_e::QER] = 0;
    curIds[rule_type_e::URR] = 0;
}

std::optional<uint8_t> IdGenerator::createId(std::string ruleId,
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

std::optional<uint8_t> IdGenerator::getId(std::string ruleId, rule_type_e ruleType) const {
    if (ids.contains(ruleId)) {
        return ids.at(ruleId);
    }
    return std::nullopt;
}

std::expected<void, std::string> PfcpRulesGenerator::run(const input::pdu_session_info &info) {
    const auto resQer = generateQers(info);
    if (!resQer.has_value()) {
        return std::unexpected(fmt::format("Unable to generate QER: {}", resQer.error()));
    }

    const auto resFar = generateFars(info);
    if (!resFar.has_value()) {
        return std::unexpected(fmt::format("Unable to generate FAR: {}", resFar.error()));
    }

    const auto resUrr = generateUrrs(info);
    if (!resUrr.has_value()) {
        return std::unexpected(fmt::format("Unable to generate URR: {}", resUrr.error()));
    }

    const auto resPdr = generatePdrs(info);
    if (!resPdr.has_value()) {
        return std::unexpected(fmt::format("Unable to generate PDR: {}", resPdr.error()));
    }
    return {};
}

std::expected<output::pdr, std::string>
PfcpRulesGenerator::generatePdr(const input::pdu_session_info &info, const input::qos_flow &qosFlow,
                                const input::pcc_rule &pcc, bool ul) {
    output::pdr pdr{};
    auto id =
        id_generator.createId(pcc.pccRuleId + (ul ? "_ul" : "_dl"), IdGenerator::rule_type_e::PDR);
    if (!id) {
        return std::unexpected("Can't generate PDR ID");
    }
    pdr.pdrId = id.value();
    pdr.precedence = pcc.precedence;
    if (ul) {
        pdr.pdi.sourceInterface = output::interface::ACCESS;
    } else {
        pdr.pdi.sourceInterface = output::interface::CORE;
    }
    if (ul && info.upInfo.has_value()) {
        pdr.pdi.localFTeid = info.upInfo->upFteid;
    }
    if (!ul) {
        pdr.pdi.dnn = info.ueProfile.dnn;
    }

    if (info.upInfo) {
        pdr.pdi.ueIpAddress = info.upInfo->ueIpAddress.value();
    } else {
        pdr.pdi.ueIpAddress = info.ueProfile.staticIpAddress.value_or("Error");
    }

    for (const auto &flowInfo : pcc.flowInformation) {
        if (ul && (!flowInfo.flowDirection || flowInfo.flowDirection.value() == "BIDIRECTIONAL" ||
                   flowInfo.flowDirection == "UPLINK")) {
            pdr.pdi.flowDescriptions.push_back(flowInfo.flowDescription);
        }
        if (!ul && (!flowInfo.flowDirection || flowInfo.flowDirection.value() == "BIDIRECTIONAL" ||
                    flowInfo.flowDirection == "DOWNLINK")) {
            pdr.pdi.flowDescriptions.push_back(flowInfo.flowDescription);
        }
    }
    pdr.pdi.qfi = qosFlow.qfi;
    id = id_generator.getId(ul ? "far_ul" : "far_dl", IdGenerator::rule_type_e::FAR);
    if (!id) {
        return std::unexpected("Can't get UL FAR ID");
    }
    pdr.farId = id.value();

    id = id_generator.getId("sessAmbr", IdGenerator::rule_type_e::QER);
    if (!id) {
        return std::unexpected("Can't get session AMBR QER ID");
    }
    pdr.qerIds.push_back(id.value());

    id = id_generator.getId(pcc.qosId, IdGenerator::rule_type_e::QER);
    if (!id) {
        return std::unexpected("Can't get QER ID");  // Пустой qosId
    }
    pdr.qerIds.push_back(id.value());

    id = id_generator.getId(pcc.chgId, IdGenerator::rule_type_e::URR);
    if (!id) {
        return std::unexpected("Can't get URR ID");
    }
    pdr.urrId = id.value();
    return pdr;
}

std::expected<void, std::string>
PfcpRulesGenerator::generatePdrs(const input::pdu_session_info &info) {
    std::expected<output::pdr, std::string> pdr;
    for (const auto &qosFlow : info.qosFlows) {
        for (const auto &pcc : qosFlow.pccRules) {
            bool need_ul = false;
            bool need_dl = false;
            for (const auto &flowInfo : pcc.flowInformation) {
                if (!flowInfo.flowDirection || flowInfo.flowDirection.value() == "BIDIRECTIONAL" ||
                    flowInfo.flowDirection == "UPLINK") {
                    need_ul = true;
                }
                if (!flowInfo.flowDirection || flowInfo.flowDirection.value() == "BIDIRECTIONAL" ||
                    flowInfo.flowDirection == "DOWNLINK") {
                    need_dl = true;
                }
            }

            if (pcc.flowInformation.size() == 0) {
                need_ul = true;
                need_dl = true;
            }

            auto id = id_generator.getId(pcc.pccRuleId + "_ul", IdGenerator::rule_type_e::PDR);
            if (id) {
                need_ul = false;
            }
            id = id_generator.getId(pcc.pccRuleId + "_dl", IdGenerator::rule_type_e::PDR);
            if (id) {
                need_dl = false;
            }

            if (need_ul) {
                pdr = generatePdr(info, qosFlow, pcc, 1);
                if (!pdr) {
                    return std::unexpected(pdr.error());
                }
                m_pdrs.push_back(pdr.value());
            }

            if (need_dl) {
                pdr = generatePdr(info, qosFlow, pcc, 0);
                if (!pdr) {
                    return std::unexpected(pdr.error());
                }
                m_pdrs.push_back(pdr.value());
            }
        }
    }
    return {};
}

std::expected<void, std::string>
PfcpRulesGenerator::generateFars(const input::pdu_session_info &info) {
    auto ulId = id_generator.createId("far_ul", IdGenerator::rule_type_e::FAR);
    auto dlId = id_generator.createId("far_dl", IdGenerator::rule_type_e::FAR);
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
PfcpRulesGenerator::generateQers(const input::pdu_session_info &info) {
    output::qer defaultQer{};
    auto newId = id_generator.createId("sessAmbr", IdGenerator::rule_type_e::QER);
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
        newId = id_generator.createId(flow.qosId, IdGenerator::rule_type_e::QER);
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
PfcpRulesGenerator::generateUrrs(const input::pdu_session_info &info) {
    // default???
    for (const auto &chg : info.chgInfos) {
        output::urr urr{};
        auto newId = id_generator.createId(chg.chgId, IdGenerator::rule_type_e::URR);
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
