#pragma once

#include "../domain/EsimModels.h"

#include <atomic>
#include <chrono>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace esim {

class LpacClient {
public:
    using ProgressCallback = std::function<void(const ProgressEvent&)>;

    explicit LpacClient(std::filesystem::path executable);

    [[nodiscard]] bool Available() const;
    [[nodiscard]] const std::filesystem::path& executable() const noexcept;

    LpaResult Execute(
        const std::vector<std::wstring>& arguments,
        std::size_t readerIndex,
        const std::wstring& customAid,
        const ProgressCallback& onProgress,
        const std::atomic_bool& cancelRequested,
        std::chrono::seconds timeout = std::chrono::seconds(300)) const;

    [[nodiscard]] static std::wstring QuoteWindowsArgument(
        const std::wstring& argument);

private:
    std::filesystem::path executable_;
};

}  // namespace esim

