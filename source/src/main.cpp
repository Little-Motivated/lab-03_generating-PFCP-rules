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
        fmt::println(stderr, "[ERROR] Path to config file is not provided");
        return -1;
    }

    // read config from file to this string
    std::ifstream config(configPath.value());
    nlohmann::json configJson = nlohmann::json::parse(config);
    fmt::println("[INFO] Config parsing complete");

    auto const pduSessionInfo = input::parse_pdu_session_info(configJson);
    if (!pduSessionInfo.has_value()) {
        fmt::println(stderr, "[ERROR] Error while parsing input config: {}",
                     pduSessionInfo.error());
        return -1;
    }

    pfcp::PfcpRulesGenerator generator;
    if (auto const res = generator.run(pduSessionInfo.value()); !res.has_value()) {
        std::cerr << "Failed to generate PFCP rules: " << res.error() << std::endl;
        return -1;
    }

    std::cout << "Generated PFCP rules:" << std::endl;
    std::cout << "    PDRs:" << std::endl;
    for (auto const &pdr : generator.getPdrs()) {
        std::cout << "        " << pdr.print() << std::endl;
    }
    std::cout << "    FARs:" << std::endl;
    for (auto const &far : generator.getFars()) {
        std::cout << "        " << far.print() << std::endl;
    }
    std::cout << "    QERs:" << std::endl;
    for (auto const &qer : generator.getQers()) {
        std::cout << "        " << qer.print() << std::endl;
    }
    std::cout << "    URRs:" << std::endl;
    for (auto const &urr : generator.getUrrs()) {
        std::cout << "        " << urr.print() << std::endl;
    }

    return 0;
}