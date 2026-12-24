#include "doctest.h"

#include "generator.hpp"
#include "parser.hpp"

#include <fstream>

TEST_CASE("Minimal config generating") {
    std::ifstream config("samples/minimal.json");
    nlohmann::json configJson = nlohmann::json::parse(config);

    auto const info_opt = input::parse_pdu_session_info(configJson);
    REQUIRE(info_opt);
    auto info = info_opt.value();

    pfcp::PfcpRulesGenerator generator;
    const auto res = generator.run(info);
    REQUIRE(res.has_value());

    CHECK_EQ(generator.getPdrs().size(), 0);
    CHECK_EQ(generator.getQers().size(), 0);
    CHECK_EQ(generator.getUrrs().size(), 0);
    CHECK_EQ(generator.getFars().size(), 2);

    const auto &fars = generator.getFars();
    CHECK_EQ(fars[0].farId, 1);
    CHECK_EQ(fars[0].applyAction, output::apply_action::FORW);
    CHECK_EQ(fars[0].destinationInterface, output::interface::CORE);
    CHECK_FALSE(fars[0].remoteFTeid.has_value());

    CHECK_EQ(fars[1].farId, 2);
    CHECK_EQ(fars[1].applyAction, output::apply_action::DROP);
    CHECK_EQ(fars[1].destinationInterface, output::interface::ACCESS);
    CHECK_FALSE(fars[1].remoteFTeid.has_value());
}

TEST_CASE("No-pcc config generating") {
    std::ifstream config("samples/no_pcc.json");
    nlohmann::json configJson = nlohmann::json::parse(config);

    auto const info_opt = input::parse_pdu_session_info(configJson);
    REQUIRE(info_opt);
    auto info = info_opt.value();

    pfcp::PfcpRulesGenerator generator;
    const auto res = generator.run(info);
    REQUIRE(res.has_value());

    CHECK_EQ(generator.getPdrs().size(), 0);
    CHECK_EQ(generator.getQers().size(), 4);
    CHECK_EQ(generator.getUrrs().size(), 4);
    CHECK_EQ(generator.getFars().size(), 2);

    const auto &fars = generator.getFars();
    CHECK_EQ(fars[0].farId, 1);
    CHECK_EQ(fars[0].applyAction, output::apply_action::FORW);
    CHECK_EQ(fars[0].destinationInterface, output::interface::CORE);
    CHECK_FALSE(fars[0].remoteFTeid.has_value());

    CHECK_EQ(fars[1].farId, 2);
    CHECK_EQ(fars[1].applyAction, output::apply_action::FORW);
    CHECK_EQ(fars[1].destinationInterface, output::interface::ACCESS);
    CHECK(fars[1].remoteFTeid.has_value());
    CHECK_EQ(fars[1].remoteFTeid->ipAddress, "100.64.1.2");
    CHECK_EQ(fars[1].remoteFTeid->teid, 321);

    const auto &qers = generator.getQers();
    CHECK_EQ(qers[0].qerId, 1);
    CHECK(qers[0].mbr.has_value());
    CHECK_EQ(qers[0].mbr->ul, 1);
    CHECK_EQ(qers[0].mbr->dl, 1);
    CHECK_FALSE(qers[0].gbr.has_value());
    CHECK_EQ(qers[0].qfi, 1);
    CHECK_EQ(qers[0].fiveQi, 11);

    CHECK_EQ(qers[3].qerId, 4);
    CHECK(qers[3].mbr.has_value());
    CHECK_EQ(qers[3].mbr->ul, 5);
    CHECK_EQ(qers[3].mbr->dl, 5);
    CHECK(qers[3].gbr.has_value());
    CHECK_EQ(qers[3].gbr->ul, 3);
    CHECK_EQ(qers[3].gbr->dl, 3);
    CHECK_EQ(qers[3].qfi, 4);
    CHECK_EQ(qers[3].fiveQi, 2);

    const auto &urrs = generator.getUrrs();
    CHECK_EQ(urrs[0].measurmentMethod, output::measurment_method::VOLUME);
    CHECK_EQ(urrs[0].reportingTriggers, output::reporting_triggers::VOLQU);
    CHECK(urrs[0].volumeQuota.has_value());
    CHECK_EQ(urrs[0].volumeQuota.value(), 300);
    CHECK_FALSE(urrs[0].threshold.has_value());

    CHECK_EQ(urrs[1].measurmentMethod, output::measurment_method::VOLUME);
    CHECK_EQ(urrs[1].reportingTriggers, output::reporting_triggers::VOLTH);
    CHECK_FALSE(urrs[1].volumeQuota.has_value());
    CHECK(urrs[1].threshold.has_value());
    CHECK_EQ(urrs[1].threshold, 200);
}
