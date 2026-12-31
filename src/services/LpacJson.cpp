#include "LpacJson.h"

#include "../../third_party/cjson/cJSON.h"

#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>

namespace esim {
namespace {

struct CJsonDeleter {
    void operator()(cJSON* value) const noexcept { cJSON_Delete(value); }
};

using JsonPtr = std::unique_ptr<cJSON, CJsonDeleter>;

JsonPtr Parse(std::string_view text) {
    auto* value = cJSON_ParseWithLength(text.data(), text.size());
    if (!value) {
        throw std::runtime_error("Invalid JSON returned by lpac");
    }
    return JsonPtr(value);
}

const cJSON* Item(const cJSON* object, const char* name) {
    return object ? cJSON_GetObjectItemCaseSensitive(object, name) : nullptr;
}

std::string String(const cJSON* object, const char* name) {
    const auto* value = Item(object, name);
    return cJSON_IsString(value) && value->valuestring ? value->valuestring : "";
}

std::string FirstString(const cJSON* object, const char* first, const char* second) {
    auto value = String(object, first);
    return value.empty() ? String(object, second) : value;
}

std::string Print(const cJSON* value) {
    if (!value) {
        return {};
    }
    char* raw = cJSON_PrintUnformatted(value);
    if (!raw) {
        return {};
    }
    std::string out(raw);
    cJSON_free(raw);
    return out;
}

std::string Detail(const cJSON* value) {
    if (cJSON_IsString(value) && value->valuestring) {
        return value->valuestring;
    }
    return Print(value);
}

}  // namespace

ParsedLpaLine ParseLpaLine(std::string_view line) {
    ParsedLpaLine parsed;
    JsonPtr root;
    try {
        root = Parse(line);
    } catch (const std::runtime_error&) {
        return parsed;
    }

    const auto type = String(root.get(), "type");
    const auto* payload = Item(root.get(), "payload");
    if (!cJSON_IsObject(payload)) {
        return parsed;
    }

    if (type == "progress") {
        parsed.type = LpacLineType::Progress;
        parsed.progress.step = String(payload, "message");
        const auto* code = Item(payload, "code");
        parsed.progress.code = cJSON_IsNumber(code) ? code->valueint : 0;
        parsed.progress.detailJson = Print(Item(payload, "data"));
        return parsed;
    }

    if (type == "lpa") {
        parsed.type = LpacLineType::Final;
        const auto* code = Item(payload, "code");
        parsed.result.code = cJSON_IsNumber(code) ? code->valueint : -1;
        parsed.result.ok = parsed.result.code == 0;
        parsed.result.message = String(payload, "message");
        const auto* data = Item(payload, "data");
        parsed.result.dataJson = Print(data);
        if (!parsed.result.ok) {
            parsed.result.detail = Detail(data);
        }
    }
    return parsed;
}

ChipInfo ParseChipInfo(std::string_view dataJson) {
    const auto root = Parse(dataJson);
    if (!cJSON_IsObject(root.get())) {
        throw std::runtime_error("lpac chip data is not an object");
    }

    ChipInfo chip;
    chip.eid = FirstString(root.get(), "eidValue", "eid");

    const auto* addresses = Item(root.get(), "EuiccConfiguredAddresses");
    if (!cJSON_IsObject(addresses)) {
        addresses = Item(root.get(), "euiccConfiguredAddresses");
    }
    chip.defaultSmdp = String(addresses, "defaultDpAddress");
    chip.rootSmds = String(addresses, "rootDsAddress");

    const auto* info2 = Item(root.get(), "EUICCInfo2");
    if (!cJSON_IsObject(info2)) {
        info2 = Item(root.get(), "euiccInfo2");
    }
    const auto* resource = Item(info2, "extCardResource");
    const auto* freeNv = Item(resource, "freeNonVolatileMemory");
    if (cJSON_IsNumber(freeNv)) {
        chip.freeNonVolatileMemory = static_cast<std::int64_t>(freeNv->valuedouble);
    }
    return chip;
}

std::vector<ProfileInfo> ParseProfiles(std::string_view dataJson) {
    const auto root = Parse(dataJson);
    if (!cJSON_IsArray(root.get())) {
        throw std::runtime_error("lpac profile data is not an array");
    }

    std::vector<ProfileInfo> profiles;
    const cJSON* item = nullptr;
    cJSON_ArrayForEach(item, root.get()) {
        if (!cJSON_IsObject(item)) {
            continue;
        }
        ProfileInfo profile;
        profile.iccid = String(item, "iccid");
        profile.aid = String(item, "isdpAid");
        profile.state = String(item, "profileState");
        profile.nickname = String(item, "profileNickname");
        profile.profileName = String(item, "profileName");
        profile.serviceProvider = String(item, "serviceProviderName");
        profile.profileClass = String(item, "profileClass");
        profiles.push_back(std::move(profile));
    }
    return profiles;
}

std::string FriendlyLpaError(const LpaResult& result) {
    if (result.cancelled) {
        return "Operation cancelled";
    }
    const auto& message = result.message;
    if (message.find("euicc_init") != std::string::npos) {
        return "No eUICC chip is present, or the inserted card is not an eSIM";
    }
    if (message.find("SCard") != std::string::npos ||
        result.detail.find("SCARD_") != std::string::npos) {
        return "The smart-card reader or card is unavailable";
    }
    if (message.empty()) {
        return result.detail.empty() ? "The eSIM operation failed" : result.detail;
    }
    return result.detail.empty() ? message : message + ": " + result.detail;
}

}  // namespace esim

