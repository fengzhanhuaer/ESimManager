#include "MainFrame.h"

#include <wx/filename.h>
#include <wx/msgdlg.h>
#include <wx/stdpaths.h>
#include <wx/wx.h>

#include <filesystem>

class ESimManagerApp final : public wxApp {
public:
    bool OnInit() override {
        if (!wxApp::OnInit()) {
            return false;
        }
        const wxFileName executable(wxStandardPaths::Get().GetExecutablePath());
        const auto lpac = std::filesystem::path(executable.GetPath().ToStdWstring()) /
                          L"lpac" / L"lpac.exe";
        auto* frame = new MainFrame(lpac);
        frame->Show();
        return true;
    }
};

wxIMPLEMENT_APP(ESimManagerApp);

