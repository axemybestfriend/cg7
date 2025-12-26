#pragma once

#include <wx/wx.h>
#include <wx/scrolwin.h>

#include "ImageScaler.h"
#include "ImageView.h"


class MainFrame : public wxFrame {
public:
    MainFrame();

private:
    ImageScaler m_scaler;

    ImageView* m_originalView{ nullptr };
    ImageView* m_scaledView{ nullptr };

    // Controls
    wxStaticText* m_scaleLabel{nullptr};
    wxSlider* m_scaleSlider{nullptr};
    wxChoice* m_methodChoice{nullptr};

private:
    void CreateUi();

    void OnSaveImage(wxCommandEvent& event);
    void OnLoadImage(wxCommandEvent& event);
    void OnTestShapes(wxCommandEvent& event);
    void OnScaleChanged(wxCommandEvent& event);
    void OnMethodChanged(wxCommandEvent& event);

    void UpdateScaledImage();
    void DisplayImage(const wxImage& img, wxStaticBitmap* target, wxScrolledWindow* scroll);

    static wxImage GenerateImageFromShapes();
};
