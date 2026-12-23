#include "output_data.hpp"

#include <format>
#include <iostream>

namespace output {

namespace {

std::string interface_to_string(const interface &i) {
    switch (i) {
    case interface::ACCESS:
        return "ACCESS";
    case interface::CORE:
        return "CORE";
    default:
        return "-";
    }
}

std::string apply_act_to_string(const apply_action &a) {
    switch (a) {
    case apply_action::DROP:
        return "DROP";
    case apply_action::FORW:
        return "FORW";
    default:
        return "-";
    }
}

std::string measurment_method_to_string(const measurment_method &m) {
    switch (m) {
    case measurment_method::VOLUME:
        return "VOLUME";
    default:
        return "-";
    }
}

std::string reporting_triggers_to_string(const reporting_triggers &t) {
    switch (t) {
    case reporting_triggers::VOLQU:
        return "VOLQU";
    case reporting_triggers::VOLTH:
        return "VOLTH";
    default:
        return "-";
    }
}

std::string fteid_to_string(const std::optional<input::f_teid> &f) {
    std::string fteid = f ? fmt::format("\n"
                                        "    teid: {}\n"
                                        "    ipAddress: {}",
                                        f.value().teid, f.value().ipAddress)
                          : "-";
    return fteid;
}

template <typename T> std::string opt_to_string(const std::optional<T> &opt) {
    if (!opt.has_value()) {
        return "-";
    }
    return fmt::format("{}", opt.value());
}

//////
/*template <typename T> std::string vec_to_string(const std::vector<T> &v) {
    std::string s = "";
    for (const auto &i : v) {
        s += fmt::format("{} ", i);
    }
    return s;
}*/

std::string bitrate_to_string(const std::optional<input::bitrate> &br) {
    if (!br.has_value()) {
        return "-";
    }
    return fmt::format("\n"
                       "  ul: {}\n"
                       "  dl: {}",
                       br.value().ul, br.value().dl);
}

}  // namespace

std::string pdr::print() const {
    std::string fteid = fteid_to_string(pdi.localFTeid);

    std::string s = fmt::format("pdrId: {}\n"
                                "precedence: {}\n"
                                "  sourceInterface: {}\n"
                                "  localFTeid: {}\n"
                                "  DNN: {}\n"
                                "  ueIpAddress: {}\n"
                                "  flowDescriptions: {}\n"
                                "  qfi: {}\n"
                                "farId: {}\n"
                                "qerIds: {}\n"
                                "urrId: {}",
                                pdrId, precedence, interface_to_string(pdi.sourceInterface), fteid,
                                opt_to_string(pdi.dnn), pdi.ueIpAddress, pdi.flowDescriptions,
                                opt_to_string(pdi.qfi), farId, qerIds, urrId);
    return s;
}

std::string far::print() const {
    std::string fteid = fteid_to_string(remoteFTeid);

    std::string s = fmt::format("farId: {}\n"
                                "applyAction: {}\n"
                                "destinationInterface: {}\n"
                                "remoteFTeid: {}",
                                farId, apply_act_to_string(applyAction),
                                interface_to_string(destinationInterface), fteid);
    return s;
}

std::string qer::print() const {
    std::string s = fmt::format("qerId: {}\n"
                                "mbr: {}\n"
                                "gbr: {}\n"
                                "qfi: {}\n"
                                "5qi: {}",
                                qerId, bitrate_to_string(mbr), bitrate_to_string(gbr),
                                opt_to_string(qfi), opt_to_string(fiveQi));
    return s;
}

std::string urr::print() const {
    std::string s = fmt::format("urrId: {}\n"
                                "measurementMethod: {}\n"
                                "reportingTriggers: {}\n"
                                "volumeQuota: {}\n"
                                "threshold: {}",
                                urrId, measurment_method_to_string(measurmentMethod),
                                reporting_triggers_to_string(reportingTriggers),
                                opt_to_string(volumeQuota), opt_to_string(threshold));
    return s;
}

}  // namespace output
