#include <wx/wx.h>

#include "MainFrame.h"

class Lab7App : public wxApp {
public:
    bool OnInit() override {
        wxInitAllImageHandlers();

        auto* frame = new MainFrame();
        frame->Show(true);
        return true;
    }
};

wxIMPLEMENT_APP(Lab7App);
