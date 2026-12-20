#include "parser.hpp"
#include "generator.hpp"

#include <iostream>

namespace input {

namespace {

const std::string defaultQosId = "defaultQos";  ///////////

uint8_t get_unique_qfi() {
    static uint8_t qfi = 0;
    qfi++;
    if (qfi == 0) {
        // fmt::println(stderr, "get_unique_qfi: Too many qos flows");  /////////////
        throw std::runtime_error("Too many qos flows");
    }
    return qfi;
}

std::optional<uint64_t> bitrate_to_int(const std::string bitrate) {
    char part = 1;
    uint64_t value;
    std::string measure_unit = "";
    for (const auto &c : bitrate) {
        if (part == 1) {
            if (std::isdigit(c)) {
                value *= 10;
                value += c - '0';
            } else if (c == ' ') {
                part = 2;
            } else {
                return std::nullopt;
            }
        } else if (part == 2) {
            if (std::isalpha(c)) {
                measure_unit += c;
            } else {
                return std::nullopt;
            }
        }
    }
    uint64_t multiply;
    if (measure_unit == "bps") {
        multiply = 1ll;
    } else if (measure_unit == "Kbps") {
        multiply = 1ll << 10;
    } else if (measure_unit == "Mbps") {
        multiply = 1ll << 20;
    } else if (measure_unit == "Gbps") {
        multiply = 1ll << 30;
    } else if (measure_unit == "Tbps") {
        multiply = 1ll << 40;
    } else {
        return std::nullopt;
    }
    return value * multiply;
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
        data.authSessionAmbr->ul = sessRule_j.at("authSessAmbr").at("uplink");
        data.authSessionAmbr->dl = sessRule_j.at("authSessAmbr").at("downlink");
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
    pcc.flowInformation = pcc_j.at("flowInfos").get<std::map<std::string, std::string>>();  // map?

    pcc.qosId = "defaultQos";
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
    flow.qosId = "defaultQos";
    if (info.sessRule != std::nullopt && info.sessRule->authSessFiveQi.has_value()) {
        flow.fiveQi = info.sessRule->authSessFiveQi.value();
    } else {
        flow.fiveQi = info.ueProfile.suscribedSessFiveQi;
    }
    for (const auto &pcc : pccRules_j) {
        if (!pcc.contains("refQosData") || pcc.at("refQosData") == "defaultQos") {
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
            auto ul = bitrate_to_int(qos.at("uplink"));
            auto dl = bitrate_to_int(qos.at("downlink"));
            if (!ul.has_value() || !dl.has_value()) {
                throw std::runtime_error("Incorrect bitrate format");
            }
            br.ul = ul.value();
            br.dl = dl.value();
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
        fmt::println("[INFO] UE profile processing complete");

        parse_gnb_info(info, json);
        fmt::println("[INFO] gNB info processing complete");

        parse_up_info(info, json);
        fmt::println("[INFO] UP info processing complete");

        parse_sess_rule(info, json);
        fmt::println("[INFO] Sess rule processing complete");

        parse_qos_flows(info, json);
        fmt::println("[INFO] qos flows processing complete");

        parse_charge_infos(info, json);
        fmt::println("[INFO] Charge infos processing complete");

    } catch (nlohmann::detail::out_of_range &e) {
        fmt::println(stderr, "[WARN] parse_pdu_session_info: {}", e.what());
        return std::unexpected("Incorrect config format");
    } catch (std::runtime_error &e) {
        return std::unexpected(e.what());
    }
    return info;
}

}  // namespace input
