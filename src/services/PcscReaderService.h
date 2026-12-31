#pragma once

#include "../domain/EsimModels.h"

#include <stdexcept>
#include <string>
#include <vector>

namespace esim {

class PcscError final : public std::runtime_error {
public:
    PcscError(long code, const std::string& message);
    [[nodiscard]] long code() const noexcept { return code_; }

private:
    long code_;
};

class PcscReaderService {
public:
    [[nodiscard]] std::vector<ReaderInfo> Enumerate() const;
    [[nodiscard]] static std::string ErrorText(long code);
};

}  // namespace esim

