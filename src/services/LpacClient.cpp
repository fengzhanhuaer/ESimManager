#include "LpacClient.h"

#include "LpacJson.h"

#include <Windows.h>

#include <algorithm>
#include <array>
#include <cwchar>
#include <map>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace esim {
namespace {

class UniqueHandle final {
public:
    UniqueHandle() = default;
    explicit UniqueHandle(HANDLE value) : value_(value) {}
    ~UniqueHandle() { reset(); }
    UniqueHandle(const UniqueHandle&) = delete;
    UniqueHandle& operator=(const UniqueHandle&) = delete;
    UniqueHandle(UniqueHandle&& other) noexcept : value_(other.release()) {}
    UniqueHandle& operator=(UniqueHandle&& other) noexcept {
        if (this != &other) {
            reset(other.release());
        }
        return *this;
    }
    [[nodiscard]] HANDLE get() const noexcept { return value_; }
    [[nodiscard]] explicit operator bool() const noexcept {
        return value_ && value_ != INVALID_HANDLE_VALUE;
    }
    HANDLE release() noexcept {
        const auto value = value_;
        value_ = nullptr;
        return value;
    }
    void reset(HANDLE value = nullptr) noexcept {
        if (*this) {
            CloseHandle(value_);
        }
        value_ = value;
    }

private:
    HANDLE value_{};
};

struct CaseInsensitiveLess {
    bool operator()(const std::wstring& left, const std::wstring& right) const {
        return _wcsicmp(left.c_str(), right.c_str()) < 0;
    }
};

std::vector<wchar_t> ChildEnvironment(
    std::size_t readerIndex, const std::wstring& customAid) {
    std::map<std::wstring, std::wstring, CaseInsensitiveLess> values;
    std::vector<std::wstring> special;

    wchar_t* raw = GetEnvironmentStringsW();
    if (!raw) {
        throw std::runtime_error("GetEnvironmentStringsW failed");
    }
    for (const wchar_t* cursor = raw; *cursor;
         cursor += std::wcslen(cursor) + 1) {
        std::wstring entry(cursor);
        const auto delimiter = entry.find(L'=', entry.starts_with(L'=') ? 1 : 0);
        if (delimiter == std::wstring::npos) {
            continue;
        }
        if (entry.starts_with(L'=')) {
            special.push_back(std::move(entry));
        } else {
            values[entry.substr(0, delimiter)] = entry.substr(delimiter + 1);
        }
    }
    FreeEnvironmentStringsW(raw);

    values[L"LPAC_APDU"] = L"pcsc";
    values[L"LPAC_HTTP"] = L"curl";
    values[L"LPAC_APDU_PCSC_DRV_IFID"] = std::to_wstring(readerIndex);
    values.erase(L"DRIVER_IFID");
    if (customAid.empty()) {
        values.erase(L"LPAC_CUSTOM_ISD_R_AID");
    } else {
        values[L"LPAC_CUSTOM_ISD_R_AID"] = customAid;
    }

    std::vector<wchar_t> block;
    const auto append = [&block](const std::wstring& entry) {
        block.insert(block.end(), entry.begin(), entry.end());
        block.push_back(L'\0');
    };
    for (const auto& entry : special) {
        append(entry);
    }
    for (const auto& [name, value] : values) {
        append(name + L"=" + value);
    }
    block.push_back(L'\0');
    return block;
}

std::string SanitizeDiagnostic(std::string text) {
    const auto marker = text.find("LPA:");
    if (marker != std::string::npos) {
        text.replace(marker, text.size() - marker, "[activation code hidden]");
    }
    constexpr std::size_t maxLength = 1000;
    if (text.size() > maxLength) {
        text.erase(0, text.size() - maxLength);
    }
    return text;
}

struct OutputState {
    std::string pending;
    std::string diagnostics;
    bool hasFinal{};
    LpaResult final;
};

void ConsumeLine(
    std::string line,
    OutputState& state,
    const LpacClient::ProgressCallback& onProgress) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    if (line.empty()) {
        return;
    }
    const auto parsed = ParseLpaLine(line);
    if (parsed.type == LpacLineType::Progress) {
        if (onProgress) {
            onProgress(parsed.progress);
        }
    } else if (parsed.type == LpacLineType::Final) {
        state.hasFinal = true;
        state.final = parsed.result;
    } else {
        if (!state.diagnostics.empty()) {
            state.diagnostics.push_back('\n');
        }
        state.diagnostics += line;
        state.diagnostics = SanitizeDiagnostic(std::move(state.diagnostics));
    }
}

void ConsumeBytes(
    std::string_view bytes,
    OutputState& state,
    const LpacClient::ProgressCallback& onProgress) {
    state.pending.append(bytes);
    std::size_t newline{};
    while ((newline = state.pending.find('\n')) != std::string::npos) {
        auto line = state.pending.substr(0, newline);
        state.pending.erase(0, newline + 1);
        ConsumeLine(std::move(line), state, onProgress);
    }
}

}  // namespace

LpacClient::LpacClient(std::filesystem::path executable)
    : executable_(std::move(executable)) {}

bool LpacClient::Available() const {
    std::error_code error;
    return std::filesystem::is_regular_file(executable_, error);
}

const std::filesystem::path& LpacClient::executable() const noexcept {
    return executable_;
}

std::wstring LpacClient::QuoteWindowsArgument(const std::wstring& argument) {
    if (!argument.empty() &&
        argument.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
        return argument;
    }

    std::wstring quoted(1, L'\"');
    std::size_t slashes{};
    for (const auto character : argument) {
        if (character == L'\\') {
            ++slashes;
        } else if (character == L'\"') {
            quoted.append(slashes * 2 + 1, L'\\');
            quoted.push_back(L'\"');
            slashes = 0;
        } else {
            quoted.append(slashes, L'\\');
            slashes = 0;
            quoted.push_back(character);
        }
    }
    quoted.append(slashes * 2, L'\\');
    quoted.push_back(L'\"');
    return quoted;
}

LpaResult LpacClient::Execute(
    const std::vector<std::wstring>& arguments,
    std::size_t readerIndex,
    const std::wstring& customAid,
    const ProgressCallback& onProgress,
    const std::atomic_bool& cancelRequested,
    std::chrono::seconds timeout) const {
    if (!Available()) {
        return {.message = "lpac_not_found",
                .detail = "lpac.exe was not found next to ESimManager"};
    }

    SECURITY_ATTRIBUTES security{};
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    HANDLE readRaw{};
    HANDLE writeRaw{};
    if (!CreatePipe(&readRaw, &writeRaw, &security, 0)) {
        return {.message = "pipe_failed", .detail = "Unable to capture lpac output"};
    }
    UniqueHandle readPipe(readRaw);
    UniqueHandle writePipe(writeRaw);
    SetHandleInformation(readPipe.get(), HANDLE_FLAG_INHERIT, 0);

    std::wstring command = QuoteWindowsArgument(executable_.wstring());
    for (const auto& argument : arguments) {
        command.push_back(L' ');
        command += QuoteWindowsArgument(argument);
    }
    std::vector<wchar_t> mutableCommand(command.begin(), command.end());
    mutableCommand.push_back(L'\0');

    std::vector<wchar_t> environment;
    try {
        environment = ChildEnvironment(readerIndex, customAid);
    } catch (const std::exception& error) {
        return {.message = "environment_failed", .detail = error.what()};
    }

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = writePipe.get();
    startup.hStdError = writePipe.get();
    startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    PROCESS_INFORMATION process{};
    const auto workingDirectory = executable_.parent_path().wstring();
    const auto created = CreateProcessW(
        executable_.c_str(), mutableCommand.data(), nullptr, nullptr, TRUE,
        CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT, environment.data(),
        workingDirectory.c_str(), &startup, &process);
    if (!created) {
        return {.message = "lpac_start_failed",
                .detail = "Unable to start lpac.exe (Windows error " +
                          std::to_string(GetLastError()) + ")"};
    }

    UniqueHandle processHandle(process.hProcess);
    UniqueHandle threadHandle(process.hThread);
    writePipe.reset();

    const auto started = std::chrono::steady_clock::now();
    bool cancelled = false;
    bool timedOut = false;
    OutputState output;
    std::array<char, 4096> buffer{};

    while (true) {
        if (cancelRequested.load()) {
            cancelled = true;
            TerminateProcess(processHandle.get(), ERROR_CANCELLED);
        } else if (std::chrono::steady_clock::now() - started > timeout) {
            timedOut = true;
            TerminateProcess(processHandle.get(), WAIT_TIMEOUT);
        }

        DWORD available{};
        if (PeekNamedPipe(readPipe.get(), nullptr, 0, nullptr, &available, nullptr) &&
            available > 0) {
            DWORD bytesRead{};
            const auto wanted = static_cast<DWORD>(
                std::min<std::size_t>(buffer.size(), available));
            if (ReadFile(readPipe.get(), buffer.data(), wanted, &bytesRead, nullptr) &&
                bytesRead > 0) {
                ConsumeBytes(std::string_view(buffer.data(), bytesRead), output, onProgress);
            }
        }

        const auto wait = WaitForSingleObject(processHandle.get(), 20);
        if (wait == WAIT_OBJECT_0) {
            DWORD remaining{};
            if (!PeekNamedPipe(readPipe.get(), nullptr, 0, nullptr, &remaining, nullptr) ||
                remaining == 0) {
                break;
            }
        }
    }

    if (!output.pending.empty()) {
        ConsumeLine(std::move(output.pending), output, onProgress);
    }
    if (cancelled) {
        return {.cancelled = true, .message = "cancelled"};
    }
    if (timedOut) {
        return {.message = "timed_out", .detail = "lpac operation timed out"};
    }
    if (output.hasFinal) {
        return output.final;
    }

    DWORD exitCode{};
    GetExitCodeProcess(processHandle.get(), &exitCode);
    return {.code = static_cast<int>(exitCode),
            .message = "lpac_no_result",
            .detail = output.diagnostics.empty()
                          ? "lpac exited without a final JSON result"
                          : output.diagnostics};
}

}  // namespace esim
