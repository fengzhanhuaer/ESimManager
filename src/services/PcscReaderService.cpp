#include "PcscReaderService.h"

#include <Windows.h>
#include <winscard.h>

#include <iomanip>
#include <sstream>
#include <vector>

namespace esim {
namespace {

class Context final {
public:
    explicit Context(SCARDCONTEXT value) : value_(value) {}
    ~Context() { SCardReleaseContext(value_); }
    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;
    [[nodiscard]] SCARDCONTEXT get() const noexcept { return value_; }

private:
    SCARDCONTEXT value_{};
};

}  // namespace

PcscError::PcscError(long code, const std::string& message)
    : std::runtime_error(message), code_(code) {}

std::string PcscReaderService::ErrorText(long code) {
    if (code == SCARD_E_NO_SERVICE || code == SCARD_E_SERVICE_STOPPED) {
        return "Windows Smart Card service is not running";
    }
    if (code == SCARD_E_NO_READERS_AVAILABLE) {
        return "No PC/SC smart-card reader was found";
    }
    std::ostringstream text;
    text << "PC/SC error 0x" << std::uppercase << std::hex
         << static_cast<unsigned long>(code);
    return text.str();
}

std::vector<ReaderInfo> PcscReaderService::Enumerate() const {
    SCARDCONTEXT raw{};
    auto status = SCardEstablishContext(SCARD_SCOPE_USER, nullptr, nullptr, &raw);
    if (status != SCARD_S_SUCCESS) {
        throw PcscError(status, ErrorText(status));
    }
    const Context context(raw);

    DWORD chars = SCARD_AUTOALLOCATE;
    wchar_t* names = nullptr;
    status = SCardListReadersW(
        context.get(), nullptr, reinterpret_cast<LPWSTR>(&names), &chars);
    if (status == SCARD_E_NO_READERS_AVAILABLE) {
        return {};
    }
    if (status != SCARD_S_SUCCESS) {
        throw PcscError(status, ErrorText(status));
    }

    std::vector<ReaderInfo> readers;
    for (const wchar_t* cursor = names; cursor && *cursor;
         cursor += std::wcslen(cursor) + 1) {
        ReaderInfo info;
        info.index = readers.size();
        info.name = cursor;

        SCARD_READERSTATEW state{};
        state.szReader = cursor;
        state.dwCurrentState = SCARD_STATE_UNAWARE;
        const auto stateStatus =
            SCardGetStatusChangeW(context.get(), 0, &state, 1);
        if (stateStatus == SCARD_S_SUCCESS) {
            info.cardPresent = (state.dwEventState & SCARD_STATE_PRESENT) != 0 &&
                               (state.dwEventState & SCARD_STATE_EMPTY) == 0;
        }
        readers.push_back(std::move(info));
    }
    if (names) {
        SCardFreeMemory(context.get(), names);
    }
    return readers;
}

}  // namespace esim
