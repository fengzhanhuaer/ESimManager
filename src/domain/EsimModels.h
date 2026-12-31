#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace esim {

struct ReaderInfo {
    std::size_t index{};
    std::wstring name;
    bool cardPresent{};
};

struct ChipInfo {
    std::string eid;
    std::string defaultSmdp;
    std::string rootSmds;
    std::int64_t freeNonVolatileMemory{-1};
};

struct ProfileInfo {
    std::string iccid;
    std::string aid;
    std::string state;
    std::string nickname;
    std::string profileName;
    std::string serviceProvider;
    std::string profileClass;
};

struct ProgressEvent {
    std::string step;
    std::string detailJson;
    int code{};
};

struct LpaResult {
    bool ok{};
    bool cancelled{};
    int code{-1};
    std::string message;
    std::string detail;
    std::string dataJson;
};

struct ChipSnapshot {
    ChipInfo chip;
    std::vector<ProfileInfo> profiles;
};

}  // namespace esim

