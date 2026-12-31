#pragma once

#include "domain/EsimModels.h"
#include "services/LpacClient.h"
#include "services/PcscReaderService.h"

#include <wx/frame.h>

#include <atomic>
#include <filesystem>
#include <functional>
#include <optional>
#include <thread>
#include <vector>

class wxButton;
class wxChoice;
class wxGauge;
class wxListCtrl;
class wxStaticText;
class wxTextCtrl;

class MainFrame final : public wxFrame {
public:
    explicit MainFrame(const std::filesystem::path& lpacExecutable);
    ~MainFrame() override;

private:
    struct WorkerOutcome {
        esim::LpaResult result;
        std::optional<esim::ChipSnapshot> snapshot;
    };

    using WorkerTask = std::function<WorkerOutcome()>;
    using WorkerDone = std::function<void(WorkerOutcome)>;

    void BuildUi();
    void BindEvents();
    void RefreshReaders();
    void LoadSnapshot();
    void RunProfileCommand(
        const wxString& label,
        std::vector<std::wstring> arguments,
        const wxString& successMessage);
    void StartWorker(const wxString& label, WorkerTask task, WorkerDone done);
    void FinishWorker();
    void UpdateControls();
    void UpdateSnapshot(const esim::ChipSnapshot& snapshot);
    void ClearSnapshot();
    void ShowOperationError(const esim::LpaResult& result);
    void OnProgress(const esim::ProgressEvent& event);

    [[nodiscard]] const esim::ReaderInfo* CurrentReader() const;
    [[nodiscard]] const esim::ProfileInfo* SelectedProfile() const;
    [[nodiscard]] std::wstring CustomAid() const;
    [[nodiscard]] esim::LpacClient::ProgressCallback ProgressCallback();

    esim::PcscReaderService readerService_;
    esim::LpacClient lpac_;
    std::vector<esim::ReaderInfo> readers_;
    std::vector<esim::ProfileInfo> profiles_;
    std::jthread worker_;
    std::atomic_bool cancelRequested_{false};
    std::atomic_bool closing_{false};
    bool busy_{};

    wxChoice* readerChoice_{};
    wxTextCtrl* aidText_{};
    wxStaticText* readerState_{};
    wxStaticText* eidValue_{};
    wxStaticText* smdpValue_{};
    wxStaticText* memoryValue_{};
    wxListCtrl* profileList_{};
    wxGauge* progress_{};
    wxStaticText* operationText_{};
    wxButton* refreshReadersButton_{};
    wxButton* loadButton_{};
    wxButton* enableButton_{};
    wxButton* disableButton_{};
    wxButton* renameButton_{};
    wxButton* deleteButton_{};
    wxButton* downloadButton_{};
    wxButton* cancelButton_{};
};
