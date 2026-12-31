#include "services/LpacClient.h"
#include "services/LpacJson.h"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {

int failures = 0;

void Check(bool condition, const char* expression, int line) {
    if (!condition) {
        ++failures;
        std::cerr << "FAILED line " << line << ": " << expression << '\n';
    }
}

#define CHECK(expression) Check(static_cast<bool>(expression), #expression, __LINE__)

void TestCommandLineQuoting() {
    CHECK(esim::LpacClient::QuoteWindowsArgument(L"plain") == L"plain");
    CHECK(esim::LpacClient::QuoteWindowsArgument(L"two words") == L"\"two words\"");
    CHECK(esim::LpacClient::QuoteWindowsArgument(L"") == L"\"\"");
    CHECK(esim::LpacClient::QuoteWindowsArgument(L"a\"b") == L"\"a\\\"b\"");
}

void TestProgressAndFinalEnvelope() {
    const auto progress = esim::ParseLpaLine(
        R"({"type":"progress","payload":{"code":0,"message":"es9p_initiate_authentication","data":null}})");
    CHECK(progress.type == esim::LpacLineType::Progress);
    CHECK(progress.progress.step == "es9p_initiate_authentication");

    const auto final = esim::ParseLpaLine(
        R"({"type":"lpa","payload":{"code":0,"message":"success","data":{"eidValue":"890123"}}})");
    CHECK(final.type == esim::LpacLineType::Final);
    CHECK(final.result.ok);
    CHECK(final.result.code == 0);
    CHECK(final.result.dataJson.find("890123") != std::string::npos);
}

void TestErrorEnvelope() {
    const auto final = esim::ParseLpaLine(
        R"({"type":"lpa","payload":{"code":-1,"message":"euicc_init","data":"SCARD_E_NO_SMARTCARD"}})");
    CHECK(final.type == esim::LpacLineType::Final);
    CHECK(!final.result.ok);
    CHECK(esim::FriendlyLpaError(final.result).find("No eUICC") != std::string::npos);
}

void TestChipParsing() {
    const auto chip = esim::ParseChipInfo(
        R"({"eidValue":"89049032000000000000000000000001","EuiccConfiguredAddresses":{"defaultDpAddress":"rsp.example","rootDsAddress":"smds.example"},"EUICCInfo2":{"extCardResource":{"freeNonVolatileMemory":12345}}})");
    CHECK(chip.eid == "89049032000000000000000000000001");
    CHECK(chip.defaultSmdp == "rsp.example");
    CHECK(chip.rootSmds == "smds.example");
    CHECK(chip.freeNonVolatileMemory == 12345);
}

void TestProfileParsing() {
    const auto profiles = esim::ParseProfiles(
        R"([{"iccid":"8986000000000000001","isdpAid":"A00001","profileState":"enabled","profileNickname":"Main","profileName":"Carrier Profile","serviceProviderName":"Carrier","profileClass":"operational"}])");
    CHECK(profiles.size() == 1);
    CHECK(profiles[0].iccid == "8986000000000000001");
    CHECK(profiles[0].nickname == "Main");
    CHECK(profiles[0].state == "enabled");
}

void TestInvalidJson() {
    const auto ignored = esim::ParseLpaLine("not-json");
    CHECK(ignored.type == esim::LpacLineType::Ignored);
    bool threw = false;
    try {
        (void)esim::ParseProfiles("{}");
    } catch (const std::runtime_error&) {
        threw = true;
    }
    CHECK(threw);
}

}  // namespace

int main() {
    TestCommandLineQuoting();
    TestProgressAndFinalEnvelope();
    TestErrorEnvelope();
    TestChipParsing();
    TestProfileParsing();
    TestInvalidJson();
    if (failures != 0) {
        std::cerr << failures << " test assertion(s) failed\n";
        return 1;
    }
    std::cout << "All ESimManager tests passed\n";
    return 0;
}

