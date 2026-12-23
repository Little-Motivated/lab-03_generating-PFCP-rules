#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <expected>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace input {

struct flow_information {
    std::string flowDescription;
    std::optional<std::string> flowDirection;
};

struct bitrate {
    double ul;
    double dl;
};

struct f_teid {
    uint32_t teid;
    std::string ipAddress;
};

struct ue_profile {
    std::string dnn;
    bitrate subscribedSessAmbr;
    uint8_t suscribedSessFiveQi;
    std::optional<std::string> staticIpAddress;
};

struct up_info {
    f_teid upFteid;
    std::optional<std::string> ueIpAddress;  // IP: string -> array<uint8_t, 4>
};

struct sess_rule {
    std::optional<bitrate> authSessionAmbr;
    std::optional<uint8_t> authSessFiveQi;
};

struct pcc_rule {
    std::string pccRuleId;
    std::vector<flow_information> flowInformation;
    std::string qosId;
    std::string chgId;
    uint8_t precedence;
};

struct qos_flow {
    std::string qosId;
    uint8_t qfi;
    std::optional<uint8_t> fiveQi;
    std::optional<bitrate> mbr;
    std::optional<bitrate> gbr;

    // keep qos flow data, not qosData directly! see explanation in .doc
    std::vector<pcc_rule> pccRules;
};

struct charging_info {
    enum class trigger_e : uint8_t {
        QUOTA_EXHAUSTED,
        QUOTA_THRESHOLD,
    };

    // chgType
    std::string chgId;  // optional
    uint32_t rgId;
    std::optional<uint64_t> quota;
    std::optional<uint64_t> threshold;
    trigger_e trigger;
};

struct pdu_session_info {
    // common info
    ue_profile ueProfile;
    std::optional<f_teid> gnbInfo;
    std::optional<up_info> upInfo;

    // pcc info
    std::optional<sess_rule> sessRule;
    std::vector<qos_flow> qosFlows;
    std::vector<charging_info> chgInfos;
};

}  // namespace input
