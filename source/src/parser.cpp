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

double bitrate_to_double(const std::string bitrate) {
    std::size_t idx;
    double val;
    try {
        val = std::stod(bitrate, &idx);
    } catch (std::exception &e) {
        throw std::runtime_error(fmt::format("Invalid bitrate: '{}'", bitrate));
    }

    std::size_t measure_unit_pos = bitrate.find_first_not_of(' ', idx);
    std::string measure_unit =
        (measure_unit_pos == std::string::npos) ? "" : bitrate.substr(measure_unit_pos);
    if (measure_unit == "bps") {
        val /= 1000;
    } else if (measure_unit == "Mbps") {
        val *= 1e3;
    } else if (measure_unit == "Gbps") {
        val *= 1e6;
    } else if (measure_unit == "Tbps") {
        val *= 1e9;
    }
    return val;
}

void parse_ue_profile(pdu_session_info &info, const nlohmann::json &json) {
    const auto &smData_j = json.at("smData");
    info.ueProfile.dnn = smData_j.at("dnn");
    info.ueProfile.subscribedSessAmbr.ul =
        bitrate_to_double(smData_j.at("sessionAmbr").at("uplink"));
    info.ueProfile.subscribedSessAmbr.dl =
        bitrate_to_double(smData_j.at("sessionAmbr").at("downlink"));
    info.ueProfile.suscribedSessFiveQi = smData_j.at("qosProfile").at("5qi");
    if (smData_j.contains("staticIpAddress")) {
        info.ueProfile.staticIpAddress = smData_j.at("staticIpAddress");
    }
}

void parse_gnb_info(pdu_session_info &info, const nlohmann::json &json) {
    const auto &gnbInfo_j = json.at("gnbInfo");
    f_teid data;
    data.teid = gnbInfo_j.at("gtpTeid").get<uint32_t>();
    data.ipAddress = gnbInfo_j.at("gnbN3Address");
    info.gnbInfo = data;
}

void parse_up_info(pdu_session_info &info, const nlohmann::json &json) {
    const auto &uplaneInfo_j = json.at("uplaneInfo");
    up_info up;
    up.upFteid.teid = uplaneInfo_j.at("upTeid").get<uint32_t>();
    up.upFteid.ipAddress = uplaneInfo_j.at("upfN3Address");
    if (uplaneInfo_j.contains("ueIpAddress")) {
        up.ueIpAddress = uplaneInfo_j.at("ueIpAddress");
    }
    info.upInfo = up;
}

void parse_sess_rule(pdu_session_info &info, const nlohmann::json &json) {
    const auto &sessRule_j = json.at("smPolicyDecision").at("sessRule");
    sess_rule data;
    if (sessRule_j.contains("authSessAmbr")) {
        input::bitrate br{};
        br.ul = bitrate_to_double(sessRule_j.at("authSessAmbr").at("uplink"));
        br.dl = bitrate_to_double(sessRule_j.at("authSessAmbr").at("downlink"));
        data.authSessionAmbr = br;
        info.sessRule = data;
    }
    if (sessRule_j.contains("authDefQos")) {
        data.authSessFiveQi = sessRule_j.at("authDefQos").at("5qi").get<uint8_t>();
        info.sessRule = data;
    }
}

pcc_rule parse_pcc_rule(const nlohmann::json &pcc_j) {
    pcc_rule pcc;
    pcc.pccRuleId = pcc_j.at("pccRuleId");
    if (pcc_j.contains("flowInfos")) {
        for (const auto &info : pcc_j["flowInfos"]) {
            input::flow_information flow_info{};
            flow_info.flowDescription = info["flowDescription"];
            if (info.contains("flowDirection")) {
                flow_info.flowDirection = info["flowDirection"];
            }
            pcc.flowInformation.push_back(flow_info);
        }
    }
    pcc.qosId = "defaultQos";
    pcc.precedence = pcc_j.at("precedence");
    if (pcc_j.contains("refQosData")) {
        pcc.qosId = pcc_j.at("refQosData");
    }
    if (pcc_j.contains("refChgData")) {
        pcc.chgId = pcc_j.at("refChgData");
    }

    return pcc;
}

void parse_qos_flows(pdu_session_info &info, const nlohmann::json &json) {
    const auto &qosDecs_j = json.at("smPolicyDecision").at("qosDecs");
    const auto &pccRules_j = json.at("smPolicyDecision").contains("pccRules")
                                 ? json.at("smPolicyDecision").at("pccRules")
                                 : nlohmann::json{};

    qos_flow defaultFlow;
    defaultFlow.qosId = "defaultQos";
    if (info.sessRule && info.sessRule->authSessFiveQi.has_value()) {
        defaultFlow.fiveQi = info.sessRule->authSessFiveQi.value();
    } else {
        defaultFlow.fiveQi = info.ueProfile.suscribedSessFiveQi;
    }
    if (info.sessRule.has_value()) {
        defaultFlow.mbr =
            info.sessRule->authSessionAmbr.value_or(info.ueProfile.subscribedSessAmbr);
    } else {
        defaultFlow.mbr = info.ueProfile.subscribedSessAmbr;
    }
    for (const auto &pcc : pccRules_j) {
        if (!pcc.contains("refQosData") || pcc.at("refQosData") == "defaultQos") {
            defaultFlow.pccRules.push_back(parse_pcc_rule(pcc));
        }
    }
    defaultFlow.qfi = get_unique_qfi();
    info.qosFlows.push_back(defaultFlow);

    for (const auto &qos : qosDecs_j) {
        qos_flow flow{};
        flow.qosId = qos.at("qosId");
        if (qos.contains("qosFlowParams")) {
            flow.fiveQi = qos.at("qosFlowParams").at("5qi").get<uint8_t>();
        }
        if (qos.contains("mbr")) {
            bitrate br;
            br.ul = bitrate_to_double(qos.at("mbr").at("uplink"));
            br.dl = bitrate_to_double(qos.at("mbr").at("downlink"));
            flow.mbr = br;
        }
        if (qos.contains("gbr")) {
            bitrate br;
            br.ul = bitrate_to_double(qos.at("gbr").at("uplink"));
            br.dl = bitrate_to_double(qos.at("gbr").at("downlink"));
            flow.gbr = br;
        }

        for (const auto &pcc : pccRules_j) {
            if (pcc.contains("refQosData") && pcc.at("refQosData") == flow.qosId) {
                flow.pccRules.push_back(parse_pcc_rule(pcc));
            }
        }
        flow.qfi = get_unique_qfi();
        info.qosFlows.push_back(flow);
    }
}

void parse_charge_infos(pdu_session_info &info, const nlohmann::json &json) {
    const auto &chgDecs_j = json.at("smPolicyDecision").at("chgDecs");  // Not exist?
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

std::expected<pdu_session_info, std::string> parse_pdu_session_info(const nlohmann::json &json) {
    pdu_session_info info;

    try {
        parse_ue_profile(info, json);
        fmt::println("[INFO] UE profile processing complete");

        if (json.contains("gnbInfo")) {
            parse_gnb_info(info, json);
            fmt::println("[INFO] gNB info processing complete");
        } else {
            fmt::println("[INFO] Config does not contain gnbInfo");
        }

        if (json.contains("uplaneInfo")) {
            parse_up_info(info, json);
            fmt::println("[INFO] UP info processing complete");
        } else {
            fmt::println("[INFO] Config does not contain uplaneInfo");
        }

        if (!json.contains("smPolicyDecision")) {
            fmt::println("[INFO] Config does not contain smPolicyDecision");
            return info;  // Error???
        }

        if (json.at("smPolicyDecision").contains("sessRule")) {
            parse_sess_rule(info, json);
            fmt::println("[INFO] Sess rule processing complete");
        } else {
            fmt::println("[INFO] Config does not contain sessRule");
        }

        if (!json.at("smPolicyDecision").contains("pccRules")) {
            fmt::println("[INFO] Config does not contain pccRules");
        }

        if (json.at("smPolicyDecision").contains("qosDecs")) {
            parse_qos_flows(info, json);
            fmt::println("[INFO] Qos flows processing complete");
        } else {
            fmt::println("[INFO] Config does not contain qosDecs");
        }

        if (json.at("smPolicyDecision").contains("chgDecs")) {
            parse_charge_infos(info, json);
            fmt::println("[INFO] Charge infos processing complete");
        } else {
            fmt::println("[INFO] There is no 'chgDecs' in smPolicyDesicion");
        }

    } catch (nlohmann::detail::out_of_range &e) {
        fmt::println(stderr, fg(fmt::color::red), "[WARN] parse_pdu_session_info: {}", e.what());
        return std::unexpected("Incorrect config format");
    } catch (std::runtime_error &e) {
        return std::unexpected(e.what());
    }
    return info;
}

}  // namespace input
