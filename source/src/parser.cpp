#include "parser.hpp"
#include "generator.hpp"

#include <iostream>

namespace input {

namespace {

uint8_t get_unique_qfi() {
    static uint8_t qfi = 0;
    qfi++;
    if (qfi == 0) {
        throw std::runtime_error("Too many qos flows");
    }
    return qfi;
}

void parse_ue_profile(pdu_session_info &info, nlohmann::json const &json) {
    const auto &smData_j = json.at("smData");
    info.ueProfile.dnn = smData_j.at("dnn");
    info.ueProfile.subscribedSessAmbr.ul = smData_j.at("sessionAmbr").at("uplink");
    info.ueProfile.subscribedSessAmbr.dl = smData_j.at("sessionAmbr").at("downlink");
    info.ueProfile.suscribedSessFiveQi = smData_j.at("qosProfile").at("5qi");
    if (smData_j.contains("staticIpAddress")) {
        info.ueProfile.staticIpAddress = smData_j.at("staticIpAddress");
    }
}

void parse_gnb_info(pdu_session_info &info, nlohmann::json const &json) {
    const auto &gnbInfo_j = json.at("gnbInfo");
    f_teid data;
    data.teid = gnbInfo_j.at("gtpTeid").get<uint32_t>();
    data.ipAddress = gnbInfo_j.at("gnbN3Address");
    info.gnbInfo = data;
}

void parse_up_info(pdu_session_info &info, nlohmann::json const &json) {
    const auto &uplaneInfo_j = json.at("uplaneInfo");
    up_info up;
    up.upFteid.teid = uplaneInfo_j.at("upTeid").get<uint32_t>();
    up.upFteid.ipAddress = uplaneInfo_j.at("upfN3Address");
    if (uplaneInfo_j.contains("ueIpAddress")) {
        up.ueIpAddress = uplaneInfo_j.at("ueIpAddress");
    }
    info.upInfo = up;
}

void parse_sess_rule(pdu_session_info &info, nlohmann::json const &json) {
    const auto &sessRule_j = json.at("smPolicyDecision").at("sessRule");
    sess_rule data;
    if (sessRule_j.contains("authSessAmbr")) {
        data.authSessionAmbr.ul = sessRule_j.at("authSessAmbr").at("uplink");
        data.authSessionAmbr.dl = sessRule_j.at("authSessAmbr").at("downlink");
        info.sessRule = data;
    }
    if (sessRule_j.contains("authDefQos")) {
        data.authSessFiveQi = sessRule_j.at("authDefQos").at("5qi").get<uint8_t>();
        info.sessRule = data;
    }
}

pcc_rule parse_pcc_rule(nlohmann::json const &pcc_j) {
    pcc_rule pcc;
    pcc.pccRuleId = pcc_j.at("pccRuleId");
    pcc.flowInformation = pcc_j.at("flowInfos").get<std::vector<std::string>>();  // map?

    pcc.qosId = "default";  // ???????
    pcc.precedence = pcc_j.at("precedence");
    if (pcc_j.contains("refQosData")) {
        pcc.qosId = pcc_j.at("refQosData");
    }
    if (pcc_j.contains("refChgData")) {  // проблема, если не заполнено?
        pcc.chgId = pcc_j.at("refChgData");
    }
    return pcc;
}

void parse_qos_flows(pdu_session_info &info, nlohmann::json const &json) {
    const auto &qosDecs_j = json.at("smPolicyDecision").at("qosDecs");
    const auto &pccRules_j = json.at("smPolicyDecision").at("pccRules");
    // add default pcc rule if empty

    qos_flow flow;
    flow.qosId = "default";
    if (info.sessRule != std::nullopt && info.sessRule->authSessFiveQi.has_value()) {
        flow.fiveQi = info.sessRule->authSessFiveQi.value();
    } else {
        flow.fiveQi = info.ueProfile.suscribedSessFiveQi;
    }
    for (const auto &pcc : pccRules_j) {
        if (!pcc.contains("refQosData") || pcc.at("refQosData") == "default") {
            flow.pccRules.push_back(parse_pcc_rule(pcc));
        }
    }
    flow.qfi = get_unique_qfi();
    info.qosFlows.push_back(flow);

    for (const auto &qos : qosDecs_j) {
        flow.qosId = qos.at("qosId");
        if (qos.contains("qosFlowParams")) {
            flow.fiveQi = qos.at("qosFlowParams").at("5qi").get<uint8_t>();
        }
        if (qos.contains("mbr")) {
            bitrate br;
            br.ul = qos.at("uplink");
            br.dl = qos.at("downlink");
            flow.mbr = br;
        }
        if (qos.contains("gbr")) {
            bitrate br;
            br.ul = qos.at("uplink");
            br.dl = qos.at("downlink");
            flow.gbr = br;
        }

        for (const auto &pcc : pccRules_j) {
            if (pcc.at("refQosData") == flow.qosId) {
                flow.pccRules.push_back(parse_pcc_rule(pcc));
            }
        }
        flow.qfi = get_unique_qfi();
        info.qosFlows.push_back(flow);
    }
}

void parse_charge_infos(pdu_session_info &info, nlohmann::json const &json) {
    const auto &chgDecs_j = json.at("chgDecs");  // Not exist?
    const auto &multipleUnitInfo_j = json.at("multipleUnitInfo");

    char flag;
    for (const auto &chg : chgDecs_j) {
        charging_info chg_info;
        flag = 0;
        if (chg.contains("chgId")) {
            chg_info.chgId = chg.at("chgId");
            flag = 1;
        }
        if (!chg.contains("ratingGroup")) {
            if (flag) {
                info.chgInfos.push_back(chg_info);
            }
            continue;
        }
        chg_info.rgId = chg.at("ratingGroup");

        for (const auto &unit : multipleUnitInfo_j) {
            if (unit.at("rg") == chg_info.rgId) {
                std::string trigger = unit.at("trigger");
                if (trigger == "QUOTA_EXHAUSTED") {
                    chg_info.trigger = charging_info::trigger_e::QUOTA_EXHAUSTED;
                } else if (trigger == "QUOTA_THRESHOLD") {
                    chg_info.trigger = charging_info::trigger_e::QUOTA_THRESHOLD;
                }

                if (unit.contains("quota")) {
                    chg_info.quota = unit.at("quota").get<uint64_t>();
                }
                if (unit.contains("threshold")) {
                    chg_info.threshold = unit.at("threshold").get<uint64_t>();
                }
                break;
            }
        }
        info.chgInfos.push_back(chg_info);
    }
}

}  // namespace

// Почему const&?
std::expected<pdu_session_info, std::string> parse_pdu_session_info(nlohmann::json const &json) {
    pdu_session_info info;

    try {
        parse_ue_profile(info, json);
        parse_gnb_info(info, json);
        parse_up_info(info, json);

        parse_sess_rule(info, json);
        parse_qos_flows(info, json);
        parse_charge_infos(info, json);
    } catch (nlohmann::detail::out_of_range &e) {
        std::cout << e.what() << "\n";
        return std::unexpected("Incorrect config format");
    } catch (std::runtime_error &e) {
        // std::cout << e.what() << "\n";
        return std::unexpected(e.what());
    }
    return info;
}

}  // namespace input
