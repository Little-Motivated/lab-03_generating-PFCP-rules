#include "generator.hpp"
#include "parser.hpp"

#include <fstream>
#include <iostream>

#include <nlohmann/json.hpp>

namespace {

std::optional<std::string> parse_path_to_config(int argc, char *argv[]) {
    if (argc < 2) {
        return std::nullopt;
    }
    return std::string(argv[1]);
}

}  // namespace

int main(int argc, char **argv) {
    auto const configPath = parse_path_to_config(argc, argv);
    if (!configPath.has_value()) {
        fmt::println(stderr, fg(fmt::color::red), "[ERROR] Path to config file is not provided");
        return -1;
    }

    // read config from file to this string
    std::ifstream config(configPath.value());
    nlohmann::json configJson = nlohmann::json::parse(config);
    fmt::println("[INFO] Config parsing complete");

    auto const pduSessionInfo = input::parse_pdu_session_info(configJson);
    if (!pduSessionInfo.has_value()) {
        fmt::println(stderr, fg(fmt::color::red), "[ERROR] Error while parsing input config: {}",
                     pduSessionInfo.error());
        return -1;
    }

    pfcp::PfcpRulesGenerator generator;
    if (const auto res = generator.run(pduSessionInfo.value()); !res.has_value()) {
        fmt::println(stderr, fg(fmt::color::red), "[ERROR] Failed to generate PFCP rules: {}",
                     res.error());
        return -1;
    }

    fmt::println(fmt::emphasis::bold, "Generated PFCP rules:");
    fmt::println(fmt::emphasis::bold | fg(fmt::color::dark_cyan), "PDRs:");
    for (const auto &pdr : generator.getPdrs()) {
        fmt::println("{}\n", pdr.print());
    }
    fmt::println(fmt::emphasis::bold | fg(fmt::color::dark_cyan), "FARs:");
    for (const auto &far : generator.getFars()) {
        fmt::println("{}\n", far.print());
    }
    fmt::println(fmt::emphasis::bold | fg(fmt::color::dark_cyan), "QERs:");
    for (const auto &qer : generator.getQers()) {
        fmt::println("{}\n", qer.print());
    }
    fmt::println(fmt::emphasis::bold | fg(fmt::color::dark_cyan), "URRs:");
    for (const auto &urr : generator.getUrrs()) {
        fmt::println("{}\n", urr.print());
    }

    return 0;
}