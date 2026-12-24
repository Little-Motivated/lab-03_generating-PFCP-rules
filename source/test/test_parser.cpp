#include "doctest.h"

#include "parser.hpp"

#include <fstream>

TEST_CASE("Minimal config") {
    std::ifstream config("samples/minimal.json");
    nlohmann::json configJson = nlohmann::json::parse(config);

    auto const info_opt = input::parse_pdu_session_info(configJson);
    REQUIRE(info_opt);
    auto info = info_opt.value();

    CHECK_EQ(info.ueProfile.dnn, "minimal");
    CHECK_EQ(info.ueProfile.subscribedSessAmbr.ul, 1e6);
    CHECK_EQ(info.ueProfile.subscribedSessAmbr.dl, 1e6);
    CHECK_EQ(info.ueProfile.suscribedSessFiveQi, 10);
}

TEST_CASE("No-pcc config parsing") {
    std::ifstream config("samples/no_pcc.json");
    nlohmann::json configJson = nlohmann::json::parse(config);

    auto const info_opt = input::parse_pdu_session_info(configJson);
    REQUIRE(info_opt);
    auto info = info_opt.value();

    CHECK_EQ(info.ueProfile.dnn, "base");
    CHECK_EQ(info.ueProfile.subscribedSessAmbr.ul, 1e6);
    CHECK_EQ(info.ueProfile.subscribedSessAmbr.dl, 1e6);
    CHECK_EQ(info.ueProfile.suscribedSessFiveQi, 10);

    REQUIRE(info.gnbInfo.has_value());
    CHECK_EQ(info.gnbInfo->ipAddress, "100.64.1.2");
    CHECK_EQ(info.gnbInfo->teid, 321);

    REQUIRE(info.upInfo.has_value());
    CHECK_EQ(info.upInfo->ueIpAddress, "10.0.0.10");
    CHECK_EQ(info.upInfo->upFteid.ipAddress, "100.64.1.1");
    CHECK_EQ(info.upInfo->upFteid.teid, 123);

    REQUIRE(info.sessRule.has_value());
    REQUIRE(info.sessRule->authSessionAmbr.has_value());
    CHECK_EQ(info.sessRule->authSessionAmbr->ul, 1);
    CHECK_EQ(info.sessRule->authSessionAmbr->dl, 1);
    CHECK_EQ(info.sessRule->authSessFiveQi, 11);

    CHECK_EQ(info.qosFlows.size(), 4);

    CHECK_EQ(info.qosFlows[0].qosId, "defaultQos");
    CHECK_EQ(info.qosFlows[0].qfi, 1);  // Не проходит из-за статической переменной в get_unique_qfi
    CHECK_EQ(info.qosFlows[0].fiveQi, 11);
    CHECK(info.qosFlows[0].mbr.has_value());
    CHECK_EQ(info.qosFlows[0].mbr->ul, 1);
    CHECK_EQ(info.qosFlows[0].mbr->dl, 1);
    CHECK_FALSE(info.qosFlows[0].gbr.has_value());
    CHECK_EQ(info.qosFlows[0].pccRules.size(), 0);

    CHECK_EQ(info.qosFlows[1].qosId, "qos1");
    CHECK_EQ(info.qosFlows[1].qfi, 2);
    CHECK_EQ(info.qosFlows[1].fiveQi, 8);
    CHECK_FALSE(info.qosFlows[1].mbr.has_value());
    CHECK_FALSE(info.qosFlows[1].gbr.has_value());
    CHECK_EQ(info.qosFlows[1].pccRules.size(), 0);

    CHECK_EQ(info.chgInfos.size(), 4);

    CHECK_EQ(info.chgInfos[0].chgId, "chg1");
    CHECK_EQ(info.chgInfos[0].rgId, 10);
    CHECK(info.chgInfos[0].quota.has_value());
    CHECK_EQ(info.chgInfos[0].quota.value(), 300);
    CHECK_FALSE(info.chgInfos[0].threshold.has_value());
    CHECK_EQ(info.chgInfos[0].trigger, input::charging_info::trigger_e::QUOTA_EXHAUSTED);

    CHECK_EQ(info.chgInfos[2].chgId, "chg3");
    CHECK_EQ(info.chgInfos[2].rgId, 30);
    CHECK(info.chgInfos[2].quota.has_value());
    CHECK_EQ(info.chgInfos[2].quota.value(), 1000);
    CHECK(info.chgInfos[2].threshold.has_value());
    CHECK_EQ(info.chgInfos[2].threshold.value(), 800);
    CHECK_EQ(info.chgInfos[2].trigger, input::charging_info::trigger_e::QUOTA_EXHAUSTED);
}
