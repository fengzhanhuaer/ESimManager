#pragma once

#include "../domain/EsimModels.h"

#include <string_view>
#include <vector>

namespace esim {

enum class LpacLineType {
    Ignored,
    Progress,
    Final,
};

struct ParsedLpaLine {
    LpacLineType type{LpacLineType::Ignored};
    ProgressEvent progress;
    LpaResult result;
};

ParsedLpaLine ParseLpaLine(std::string_view line);
ChipInfo ParseChipInfo(std::string_view dataJson);
std::vector<ProfileInfo> ParseProfiles(std::string_view dataJson);
std::string FriendlyLpaError(const LpaResult& result);

}  // namespace esim

