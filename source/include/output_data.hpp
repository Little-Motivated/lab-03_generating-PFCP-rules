#pragma once

#include "input_data.hpp"

#include <string>

#include <fmt/color.h>
#include <fmt/format.h>
#include <fmt/ranges.h>

namespace output {

enum class interface { ACCESS, CORE };

enum class apply_action { DROP, FORW };

enum class measurment_method { VOLUME };

enum class reporting_triggers { VOLQU, VOLTH };

struct pdi_s {
    interface sourceInterface;
    std::optional<input::f_teid> localFTeid;  // flags???
    std::optional<std::string> dnn;           // optional???
    std::string ueIpAddress;
    std::vector<std::string> flowDescriptions;

    std::optional<uint8_t> qfi;
};

struct pdr {
    uint8_t pdrId;
    uint8_t precedence;
    pdi_s pdi;

    uint8_t farId;
    std::vector<uint8_t> qerIds;
    uint8_t urrId;

    std::string print() const;
};

struct far {
    uint8_t farId;
    apply_action applyAction;
    interface destinationInterface;
    std::optional<input::f_teid> remoteFTeid;

    std::string print() const;
};

struct qer {
    uint8_t qerId;
    std::optional<input::bitrate> mbr;
    std::optional<input::bitrate> gbr;
    std::optional<uint8_t> qfi;
    std::optional<uint8_t> fiveQi;

    std::string print() const;
};

struct urr {
    uint8_t urrId;
    measurment_method measurmentMethod;
    reporting_triggers reportingTriggers;
    std::optional<uint64_t> volumeQuota;
    std::optional<uint64_t> threshold;

    std::string print() const;
};

}  // namespace output
