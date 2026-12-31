#include "MainFrame.h"

#include "services/LpacJson.h"

#include <wx/button.h>
#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/gauge.h>
#include <wx/listctrl.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>
#include <wx/statline.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/textdlg.h>

#include <algorithm>
#include <chrono>
#include <memory>
#include <string>
#include <utility>

namespace {

wxString Utf8(const std::string& text) {
    return wxString::FromUTF8(text);
}

wxString MaskIdentifier(const std::string& value) {
    if (value.size() <= 12) {
        return Utf8(value);
    }
    return Utf8(value.substr(0, 8) + "••••••" + value.substr(value.size() - 4));
}

wxString ProfileTitle(const esim::ProfileInfo& profile) {
    if (!profile.nickname.empty()) {
        return Utf8(profile.nickname);
    }
    if (!profile.profileName.empty()) {
        return Utf8(profile.profileName);
    }
    return wxS("未命名 Profile");
}

bool ProfileIsEnabled(const esim::ProfileInfo& profile) {
    return Utf8(profile.state).CmpNoCase("enabled") == 0;
}

wxString ProgressLabel(const std::string& step) {
    if (step == "es10a_get_euicc_configured_addresses") return wxS("读取 SM-DP+ 配置");
    if (step == "es10b_get_euicc_challenge_and_info") return wxS("读取 eUICC 挑战");
    if (step == "es9p_initiate_authentication") return wxS("连接并认证 SM-DP+");
    if (step == "es10b_authenticate_server") return wxS("验证服务器");
    if (step == "es9p_authenticate_client") return wxS("验证 eUICC");
    if (step == "es8p_metadata_parse") return wxS("读取 Profile 信息");
    if (step == "es10b_prepare_download") return wxS("准备下载");
    if (step == "es9p_get_bound_profile_package") return wxS("下载 Profile");
    if (step == "es10b_load_bound_profile_package") return wxS("写入 eUICC");
    return step.empty() ? wxString(wxS("处理中")) : Utf8(step);
}

class DownloadDialog final : public wxDialog {
public:
    explicit DownloadDialog(wxWindow* parent)
        : wxDialog(parent, wxID_ANY, wxS("下载 eSIM Profile"), wxDefaultPosition,
                   wxSize(520, 300), wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER) {
        auto* root = new wxBoxSizer(wxVERTICAL);
        auto* form = new wxFlexGridSizer(2, 10, 10);
        form->AddGrowableCol(1, 1);
        form->Add(new wxStaticText(this, wxID_ANY, wxS("激活码")), 0, wxALIGN_CENTER_VERTICAL);
        activation_ = new wxTextCtrl(this, wxID_ANY, {}, wxDefaultPosition, wxDefaultSize,
                                     wxTE_PASSWORD);
        activation_->SetHint(wxS("LPA:1$sm-dp+地址$匹配码"));
        form->Add(activation_, 1, wxEXPAND);
        form->Add(new wxStaticText(this, wxID_ANY, wxS("确认码（可选）")), 0,
                  wxALIGN_CENTER_VERTICAL);
        confirmation_ = new wxTextCtrl(this, wxID_ANY, {}, wxDefaultPosition,
                                       wxDefaultSize, wxTE_PASSWORD);
        form->Add(confirmation_, 1, wxEXPAND);
        form->Add(new wxStaticText(this, wxID_ANY, wxS("IMEI（可选）")), 0,
                  wxALIGN_CENTER_VERTICAL);
        imei_ = new wxTextCtrl(this, wxID_ANY);
        form->Add(imei_, 1, wxEXPAND);
        root->Add(form, 1, wxEXPAND | wxALL, 16);
        root->Add(new wxStaticText(
                      this, wxID_ANY,
                      wxS("激活码只在本次操作的内存和 lpac 子进程中使用，不写入配置或日志。")),
                  0, wxLEFT | wxRIGHT | wxBOTTOM, 16);
        root->Add(CreateSeparatedButtonSizer(wxOK | wxCANCEL), 0,
                  wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 16);
        SetSizerAndFit(root);
        SetMinSize(wxSize(520, 270));
        Bind(wxEVT_BUTTON, [this](wxCommandEvent& event) {
            if (activation_->GetValue().Trim().empty()) {
                wxMessageBox(wxS("请输入激活码。"), wxS("缺少激活码"),
                             wxOK | wxICON_WARNING, this);
                return;
            }
            event.Skip();
        }, wxID_OK);
    }

    [[nodiscard]] wxString ActivationCode() const { return activation_->GetValue(); }
    [[nodiscard]] wxString ConfirmationCode() const { return confirmation_->GetValue(); }
    [[nodiscard]] wxString Imei() const { return imei_->GetValue(); }

private:
    wxTextCtrl* activation_{};
    wxTextCtrl* confirmation_{};
    wxTextCtrl* imei_{};
};

}  // namespace

MainFrame::MainFrame(const std::filesystem::path& lpacExecutable)
    : wxFrame(nullptr, wxID_ANY, "ESimManager", wxDefaultPosition, wxSize(980, 680)),
      lpac_(lpacExecutable) {
    BuildUi();
    BindEvents();
    Centre();
    RefreshReaders();
}

MainFrame::~MainFrame() {
    closing_ = true;
    cancelRequested_.store(true);
    if (worker_.joinable()) {
        worker_.join();
    }
}

void MainFrame::BuildUi() {
    auto* root = new wxBoxSizer(wxVERTICAL);

    auto* readerBox = new wxStaticBoxSizer(wxVERTICAL, this, wxS("设备"));
    auto* readerRow = new wxBoxSizer(wxHORIZONTAL);
    readerRow->Add(new wxStaticText(this, wxID_ANY, wxS("PC/SC 读卡器")), 0,
                   wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
    readerChoice_ = new wxChoice(this, wxID_ANY);
    readerRow->Add(readerChoice_, 1, wxRIGHT, 8);
    refreshReadersButton_ = new wxButton(this, wxID_ANY, wxS("刷新设备"));
    readerRow->Add(refreshReadersButton_, 0, wxRIGHT, 8);
    loadButton_ = new wxButton(this, wxID_ANY, wxS("读取 eUICC"));
    readerRow->Add(loadButton_, 0);
    readerBox->Add(readerRow, 0, wxEXPAND | wxALL, 10);

    auto* aidRow = new wxBoxSizer(wxHORIZONTAL);
    aidRow->Add(new wxStaticText(this, wxID_ANY, wxS("自定义 ISD-R AID（可选）")), 0,
                wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
    aidText_ = new wxTextCtrl(this, wxID_ANY);
    aidText_->SetHint(wxS("双 SE 卡可在此指定 AID；普通 eUICC 留空"));
    aidRow->Add(aidText_, 1);
    readerBox->Add(aidRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
    readerState_ = new wxStaticText(this, wxID_ANY, wxS("正在读取设备状态…"));
    readerBox->Add(readerState_, 0, wxLEFT | wxRIGHT | wxBOTTOM, 10);
    root->Add(readerBox, 0, wxEXPAND | wxALL, 12);

    auto* chipBox = new wxStaticBoxSizer(wxVERTICAL, this, wxS("eUICC 芯片"));
    auto* chipGrid = new wxFlexGridSizer(2, 8, 18);
    chipGrid->Add(new wxStaticText(this, wxID_ANY, "EID"), 0);
    eidValue_ = new wxStaticText(this, wxID_ANY, wxS("—"));
    chipGrid->Add(eidValue_, 1, wxEXPAND);
    chipGrid->Add(new wxStaticText(this, wxID_ANY, wxS("默认 SM-DP+")), 0);
    smdpValue_ = new wxStaticText(this, wxID_ANY, wxS("—"));
    chipGrid->Add(smdpValue_, 1, wxEXPAND);
    chipGrid->Add(new wxStaticText(this, wxID_ANY, wxS("可用空间")), 0);
    memoryValue_ = new wxStaticText(this, wxID_ANY, wxS("—"));
    chipGrid->Add(memoryValue_, 1, wxEXPAND);
    chipGrid->AddGrowableCol(1, 1);
    chipBox->Add(chipGrid, 1, wxEXPAND | wxALL, 10);
    root->Add(chipBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 12);

    auto* profilesBox = new wxStaticBoxSizer(wxVERTICAL, this, "eSIM Profiles");
    profileList_ = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                  wxLC_REPORT | wxLC_SINGLE_SEL | wxLC_HRULES);
    profileList_->AppendColumn(wxS("名称"), wxLIST_FORMAT_LEFT, 180);
    profileList_->AppendColumn(wxS("运营商"), wxLIST_FORMAT_LEFT, 180);
    profileList_->AppendColumn("ICCID", wxLIST_FORMAT_LEFT, 210);
    profileList_->AppendColumn(wxS("状态"), wxLIST_FORMAT_LEFT, 90);
    profileList_->AppendColumn(wxS("类型"), wxLIST_FORMAT_LEFT, 110);
    profilesBox->Add(profileList_, 1, wxEXPAND | wxALL, 8);

    auto* actions = new wxBoxSizer(wxHORIZONTAL);
    enableButton_ = new wxButton(this, wxID_ANY, wxS("启用"));
    disableButton_ = new wxButton(this, wxID_ANY, wxS("停用"));
    renameButton_ = new wxButton(this, wxID_ANY, wxS("修改昵称"));
    deleteButton_ = new wxButton(this, wxID_ANY, wxS("删除"));
    downloadButton_ = new wxButton(this, wxID_ANY, wxS("下载新 Profile"));
    actions->Add(enableButton_, 0, wxRIGHT, 8);
    actions->Add(disableButton_, 0, wxRIGHT, 8);
    actions->Add(renameButton_, 0, wxRIGHT, 8);
    actions->Add(deleteButton_, 0, wxRIGHT, 8);
    actions->AddStretchSpacer();
    actions->Add(downloadButton_, 0);
    profilesBox->Add(actions, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);
    root->Add(profilesBox, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 12);

    auto* progressRow = new wxBoxSizer(wxHORIZONTAL);
    operationText_ = new wxStaticText(this, wxID_ANY, wxS("就绪"));
    progressRow->Add(operationText_, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
    progress_ = new wxGauge(this, wxID_ANY, 100);
    progressRow->Add(progress_, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
    cancelButton_ = new wxButton(this, wxID_ANY, wxS("取消"));
    progressRow->Add(cancelButton_, 0);
    root->Add(progressRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 12);

    SetSizer(root);
    CreateStatusBar();
    SetStatusText(wxS("ESimManager 使用本机 PC/SC；当前不会自动执行任何 Profile 写操作。"));
    UpdateControls();
}

void MainFrame::BindEvents() {
    refreshReadersButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { RefreshReaders(); });
    loadButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { LoadSnapshot(); });
    readerChoice_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        ClearSnapshot();
        UpdateControls();
    });
    profileList_->Bind(wxEVT_LIST_ITEM_SELECTED,
                       [this](wxListEvent&) { UpdateControls(); });
    profileList_->Bind(wxEVT_LIST_ITEM_DESELECTED,
                       [this](wxListEvent&) { UpdateControls(); });

    enableButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        const auto* profile = SelectedProfile();
        if (!profile) return;
        if (wxMessageBox(wxS("确认启用 “") + ProfileTitle(*profile) +
                         wxS("”？\n\n同一 eUICC 上当前启用的 Profile 可能会被停用。"),
                         wxS("确认启用"), wxYES_NO | wxNO_DEFAULT | wxICON_WARNING,
                         this) != wxYES) {
            return;
        }
        RunProfileCommand(wxS("正在启用 Profile"), {L"profile", L"enable",
                          wxString::FromUTF8(profile->iccid).ToStdWstring()},
                          wxS("Profile 已启用"));
    });
    disableButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        const auto* profile = SelectedProfile();
        if (!profile) return;
        if (wxMessageBox(wxS("确认停用 “") + ProfileTitle(*profile) + wxS("”？"),
                         wxS("确认停用"), wxYES_NO | wxNO_DEFAULT | wxICON_WARNING,
                         this) != wxYES) {
            return;
        }
        RunProfileCommand(wxS("正在停用 Profile"), {L"profile", L"disable",
                          wxString::FromUTF8(profile->iccid).ToStdWstring()},
                          wxS("Profile 已停用"));
    });
    deleteButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        const auto* profile = SelectedProfile();
        if (!profile) return;
        const auto warning = wxS("永久删除 “") + ProfileTitle(*profile) +
                             wxS("”？\n\nICCID：") + MaskIdentifier(profile->iccid) +
                             wxS("\n此操作通常无法撤销。");
        if (wxMessageBox(warning, wxS("确认永久删除"),
                         wxYES_NO | wxNO_DEFAULT | wxICON_ERROR, this) != wxYES) {
            return;
        }
        RunProfileCommand(wxS("正在删除 Profile"), {L"profile", L"delete",
                          wxString::FromUTF8(profile->iccid).ToStdWstring()},
                          wxS("Profile 已删除"));
    });
    renameButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        const auto* profile = SelectedProfile();
        if (!profile) return;
        wxTextEntryDialog dialog(this, wxS("输入新的 Profile 昵称："), wxS("修改昵称"),
                                 Utf8(profile->nickname));
        if (dialog.ShowModal() != wxID_OK) return;
        RunProfileCommand(wxS("正在修改昵称"), {L"profile", L"nickname",
                          wxString::FromUTF8(profile->iccid).ToStdWstring(),
                          dialog.GetValue().ToStdWstring()}, wxS("昵称已更新"));
    });
    downloadButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        const auto* reader = CurrentReader();
        if (!reader || !reader->cardPresent) return;
        DownloadDialog dialog(this);
        if (dialog.ShowModal() != wxID_OK) return;
        std::vector<std::wstring> arguments{
            L"profile", L"download", L"-a", dialog.ActivationCode().ToStdWstring()};
        if (!dialog.ConfirmationCode().empty()) {
            arguments.emplace_back(L"-c");
            arguments.push_back(dialog.ConfirmationCode().ToStdWstring());
        }
        if (!dialog.Imei().empty()) {
            arguments.emplace_back(L"-i");
            arguments.push_back(dialog.Imei().ToStdWstring());
        }
        RunProfileCommand(wxS("正在下载 Profile"), std::move(arguments),
                          wxS("Profile 下载完成"));
    });
    cancelButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        cancelRequested_.store(true);
        operationText_->SetLabel(wxS("正在取消…"));
        cancelButton_->Disable();
    });
    Bind(wxEVT_CLOSE_WINDOW, [this](wxCloseEvent& event) {
        closing_ = true;
        cancelRequested_.store(true);
        if (worker_.joinable()) {
            worker_.join();
        }
        event.Skip();
    });
}

void MainFrame::RefreshReaders() {
    if (busy_) return;
    try {
        readers_ = readerService_.Enumerate();
        readerChoice_->Clear();
        for (const auto& reader : readers_) {
            wxString label(reader.name);
            label += reader.cardPresent ? wxS("  — 已插卡") : wxS("  — 未插卡");
            readerChoice_->Append(label);
        }
        if (!readers_.empty()) {
            readerChoice_->SetSelection(0);
            readerState_->SetLabel(readers_[0].cardPresent
                ? wxS("读卡器已连接，检测到智能卡。可以读取 eUICC。")
                : wxS("读卡器已连接，目前没有芯片/智能卡。插入后点击“刷新设备”。"));
        } else {
            readerState_->SetLabel(wxS("没有检测到 PC/SC 读卡器。请连接 USB 读卡器后刷新。"));
        }
    } catch (const esim::PcscError& error) {
        readers_.clear();
        readerChoice_->Clear();
        readerState_->SetLabel(wxS("PC/SC 不可用：") + Utf8(error.what()));
    }
    ClearSnapshot();
    UpdateControls();
}

const esim::ReaderInfo* MainFrame::CurrentReader() const {
    const auto selection = readerChoice_->GetSelection();
    if (selection == wxNOT_FOUND || static_cast<std::size_t>(selection) >= readers_.size()) {
        return nullptr;
    }
    return &readers_[static_cast<std::size_t>(selection)];
}

const esim::ProfileInfo* MainFrame::SelectedProfile() const {
    const auto selected = profileList_->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    if (selected < 0 || static_cast<std::size_t>(selected) >= profiles_.size()) {
        return nullptr;
    }
    return &profiles_[static_cast<std::size_t>(selected)];
}

std::wstring MainFrame::CustomAid() const {
    wxString aid = aidText_->GetValue();
    aid.Replace(" ", "");
    return aid.Upper().ToStdWstring();
}

esim::LpacClient::ProgressCallback MainFrame::ProgressCallback() {
    return [this](const esim::ProgressEvent& event) {
        if (closing_) return;
        CallAfter([this, event] {
            if (!closing_) OnProgress(event);
        });
    };
}

void MainFrame::LoadSnapshot() {
    const auto* reader = CurrentReader();
    if (!reader || !reader->cardPresent || busy_) return;
    const auto readerIndex = reader->index;
    const auto aid = CustomAid();
    StartWorker(wxS("正在读取 eUICC…"),
        [this, readerIndex, aid] {
            WorkerOutcome outcome;
            auto chipResult = lpac_.Execute({L"chip", L"info"}, readerIndex, aid,
                                             ProgressCallback(), cancelRequested_,
                                             std::chrono::seconds(90));
            if (!chipResult.ok) {
                outcome.result = std::move(chipResult);
                return outcome;
            }
            auto profileResult = lpac_.Execute({L"profile", L"list"}, readerIndex, aid,
                                                ProgressCallback(), cancelRequested_,
                                                std::chrono::seconds(90));
            if (!profileResult.ok) {
                outcome.result = std::move(profileResult);
                return outcome;
            }
            try {
                esim::ChipSnapshot snapshot;
                snapshot.chip = esim::ParseChipInfo(chipResult.dataJson);
                snapshot.profiles = esim::ParseProfiles(profileResult.dataJson);
                outcome.snapshot = std::move(snapshot);
                outcome.result = {.ok = true, .code = 0, .message = "success"};
            } catch (const std::exception& error) {
                outcome.result = {.message = "parse_failed", .detail = error.what()};
            }
            return outcome;
        },
        [this](WorkerOutcome outcome) {
            if (outcome.result.ok && outcome.snapshot) {
                UpdateSnapshot(*outcome.snapshot);
                operationText_->SetLabel(wxS("读取完成"));
            } else {
                ShowOperationError(outcome.result);
            }
        });
}

void MainFrame::RunProfileCommand(
    const wxString& label,
    std::vector<std::wstring> arguments,
    const wxString& successMessage) {
    const auto* reader = CurrentReader();
    if (!reader || !reader->cardPresent || busy_) return;
    const auto readerIndex = reader->index;
    const auto aid = CustomAid();
    StartWorker(label,
        [this, readerIndex, aid, arguments = std::move(arguments)] {
            WorkerOutcome outcome;
            outcome.result = lpac_.Execute(arguments, readerIndex, aid, ProgressCallback(),
                                           cancelRequested_, std::chrono::seconds(600));
            return outcome;
        },
        [this, successMessage](WorkerOutcome outcome) {
            if (!outcome.result.ok) {
                ShowOperationError(outcome.result);
                return;
            }
            wxMessageBox(successMessage, wxS("操作成功"), wxOK | wxICON_INFORMATION, this);
            CallAfter([this] { LoadSnapshot(); });
        });
}

void MainFrame::StartWorker(const wxString& label, WorkerTask task, WorkerDone done) {
    if (busy_) return;
    if (worker_.joinable()) {
        worker_.join();
    }
    cancelRequested_.store(false);
    busy_ = true;
    operationText_->SetLabel(label);
    progress_->Pulse();
    UpdateControls();
    worker_ = std::jthread(
        [this, task = std::move(task), done = std::move(done)]() mutable {
            auto outcome = task();
            if (closing_) return;
            CallAfter([this, outcome = std::move(outcome), done = std::move(done)]() mutable {
                if (closing_) return;
                FinishWorker();
                done(std::move(outcome));
            });
        });
}

void MainFrame::FinishWorker() {
    busy_ = false;
    progress_->SetValue(0);
    cancelRequested_.store(false);
    UpdateControls();
}

void MainFrame::OnProgress(const esim::ProgressEvent& event) {
    operationText_->SetLabel(ProgressLabel(event.step));
    progress_->Pulse();
}

void MainFrame::UpdateSnapshot(const esim::ChipSnapshot& snapshot) {
    eidValue_->SetLabel(snapshot.chip.eid.empty() ? wxString(wxS("—"))
                                                  : MaskIdentifier(snapshot.chip.eid));
    eidValue_->SetToolTip(Utf8(snapshot.chip.eid));
    smdpValue_->SetLabel(snapshot.chip.defaultSmdp.empty()
                            ? wxString(wxS("未设置")) : Utf8(snapshot.chip.defaultSmdp));
    memoryValue_->SetLabel(snapshot.chip.freeNonVolatileMemory < 0
                              ? wxString(wxS("未知"))
                              : wxString::Format(wxS("%lld 字节"),
                                  static_cast<long long>(snapshot.chip.freeNonVolatileMemory)));
    profiles_ = snapshot.profiles;
    profileList_->DeleteAllItems();
    for (std::size_t i = 0; i < profiles_.size(); ++i) {
        const auto& profile = profiles_[i];
        const auto row = profileList_->InsertItem(static_cast<long>(i), ProfileTitle(profile));
        profileList_->SetItem(row, 1, Utf8(profile.serviceProvider));
        profileList_->SetItem(row, 2, MaskIdentifier(profile.iccid));
        profileList_->SetItem(row, 3, ProfileIsEnabled(profile) ? wxS("已启用")
                                                                : wxS("已停用"));
        profileList_->SetItem(row, 4, Utf8(profile.profileClass));
    }
    UpdateControls();
}

void MainFrame::ClearSnapshot() {
    profiles_.clear();
    if (profileList_) profileList_->DeleteAllItems();
    if (eidValue_) eidValue_->SetLabel(wxS("—"));
    if (smdpValue_) smdpValue_->SetLabel(wxS("—"));
    if (memoryValue_) memoryValue_->SetLabel(wxS("—"));
}

void MainFrame::ShowOperationError(const esim::LpaResult& result) {
    if (result.cancelled) {
        operationText_->SetLabel(wxS("操作已取消"));
        return;
    }
    operationText_->SetLabel(wxS("操作失败"));
    wxMessageBox(wxS("eSIM 操作失败：\n") + Utf8(esim::FriendlyLpaError(result)),
                 wxS("操作失败"), wxOK | wxICON_ERROR, this);
}

void MainFrame::UpdateControls() {
    const auto* reader = CurrentReader();
    const auto hasCard = reader && reader->cardPresent;
    const auto* profile = SelectedProfile();
    const auto selected = profile != nullptr;
    refreshReadersButton_->Enable(!busy_);
    readerChoice_->Enable(!busy_ && !readers_.empty());
    aidText_->Enable(!busy_);
    loadButton_->Enable(!busy_ && hasCard && lpac_.Available());
    downloadButton_->Enable(!busy_ && hasCard && lpac_.Available());
    enableButton_->Enable(!busy_ && selected && !ProfileIsEnabled(*profile));
    disableButton_->Enable(!busy_ && selected && ProfileIsEnabled(*profile));
    renameButton_->Enable(!busy_ && selected);
    deleteButton_->Enable(!busy_ && selected && !ProfileIsEnabled(*profile));
    cancelButton_->Enable(busy_ && !cancelRequested_.load());
}
