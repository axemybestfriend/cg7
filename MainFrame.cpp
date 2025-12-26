#include "MainFrame.h"

#include <wx/filedlg.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/dcbuffer.h>

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, "Lab 7", wxDefaultPosition, wxSize(1200, 800))
{
    CreateUi();
    Centre();
}

void MainFrame::CreateUi() {
    auto* root = new wxPanel(this, wxID_ANY);

    auto* controls = new wxPanel(root, wxID_ANY);
    auto* controlsSizer = new wxBoxSizer(wxHORIZONTAL);

    auto* loadBtn = new wxButton(controls, wxID_ANY,
        wxString::FromUTF8(u8"Загрузить изображение"));
    loadBtn->Bind(wxEVT_BUTTON, &MainFrame::OnLoadImage, this);
    controlsSizer->Add(loadBtn, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

    auto* shapesBtn = new wxButton(controls, wxID_ANY,
        wxString::FromUTF8(u8"Тестовые фигуры"));
    shapesBtn->Bind(wxEVT_BUTTON, &MainFrame::OnTestShapes, this);
    controlsSizer->Add(shapesBtn, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

    auto* saveBtn = new wxButton(controls, wxID_ANY,
        wxString::FromUTF8(u8"Сохранить результат"));
    saveBtn->Bind(wxEVT_BUTTON, &MainFrame::OnSaveImage, this);
    controlsSizer->Add(saveBtn, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

    {
        auto* methodPanel = new wxPanel(controls, wxID_ANY);
        auto* methodSizer = new wxBoxSizer(wxVERTICAL);

        auto* methodLabel = new wxStaticText(methodPanel, wxID_ANY,
            wxString::FromUTF8(u8"Метод"));
        methodSizer->Add(methodLabel, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 3);

        wxArrayString methods;
        methods.Add(ImageScaler::NEAREST_NEIGHBOR);
        methods.Add(ImageScaler::BICUBIC);

        m_methodChoice = new wxChoice(methodPanel, wxID_ANY, wxDefaultPosition, wxDefaultSize, methods);
        m_methodChoice->SetSelection(0);
        m_methodChoice->Bind(wxEVT_CHOICE, &MainFrame::OnMethodChanged, this);
        methodSizer->Add(m_methodChoice, 0, wxALIGN_CENTER_HORIZONTAL);

        methodPanel->SetSizer(methodSizer);
        controlsSizer->Add(methodPanel, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);
    }

    {
        auto* scalePanel = new wxPanel(controls, wxID_ANY);
        auto* scaleSizer = new wxBoxSizer(wxVERTICAL);

        m_scaleLabel = new wxStaticText(scalePanel, wxID_ANY,
            wxString::FromUTF8(u8"Масштаб (100%)"));
        scaleSizer->Add(m_scaleLabel, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 3);

        m_scaleSlider = new wxSlider(scalePanel, wxID_ANY, 100, 0, 400,
            wxDefaultPosition, wxSize(420, -1),
            wxSL_HORIZONTAL | wxSL_AUTOTICKS | wxSL_LABELS);
        m_scaleSlider->SetTickFreq(100);
        m_scaleSlider->Bind(wxEVT_SLIDER, &MainFrame::OnScaleChanged, this);
        scaleSizer->Add(m_scaleSlider, 0, wxALIGN_CENTER_HORIZONTAL);

        scalePanel->SetSizer(scaleSizer);
        controlsSizer->Add(scalePanel, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);
    }

    controls->SetSizer(controlsSizer);

    auto* viewPanel = new wxPanel(root, wxID_ANY);
    auto* viewSizer = new wxBoxSizer(wxHORIZONTAL);

    {
        auto* box = new wxStaticBox(viewPanel, wxID_ANY,
            wxString::FromUTF8(u8"Оригинальное изображение"));
        auto* boxSizer = new wxStaticBoxSizer(box, wxVERTICAL);

        m_originalView = new ImageView(viewPanel);
        boxSizer->Add(m_originalView, 1, wxEXPAND | wxALL, 5);

        viewSizer->Add(boxSizer, 1, wxEXPAND | wxALL, 5);
    }

    {
        auto* box = new wxStaticBox(viewPanel, wxID_ANY,
            wxString::FromUTF8(u8"Масштабированное изображение"));
        auto* boxSizer = new wxStaticBoxSizer(box, wxVERTICAL);

        m_scaledView = new ImageView(viewPanel);
        boxSizer->Add(m_scaledView, 1, wxEXPAND | wxALL, 5);

        viewSizer->Add(boxSizer, 1, wxEXPAND | wxALL, 5);
    }

    viewPanel->SetSizer(viewSizer);

    auto* rootSizer = new wxBoxSizer(wxVERTICAL);
    rootSizer->Add(controls, 0, wxEXPAND | wxALL, 5);
    rootSizer->Add(viewPanel, 1, wxEXPAND | wxALL, 5);
    root->SetSizer(rootSizer);
}

void MainFrame::OnLoadImage(wxCommandEvent& WXUNUSED(event)) {
    wxFileDialog openFileDialog(
        this,
        wxString::FromUTF8(u8"Выберите изображение"),
        wxEmptyString,
        wxEmptyString,
        "Images (*.jpg;*.jpeg;*.png;*.bmp)|*.jpg;*.jpeg;*.png;*.bmp|All files (*.*)|*.*",
        wxFD_OPEN | wxFD_FILE_MUST_EXIST
    );

    if (openFileDialog.ShowModal() != wxID_OK) return;

    wxImage img;
    if (!img.LoadFile(openFileDialog.GetPath())) {
        wxMessageBox(wxString::FromUTF8(u8"Ошибка загрузки изображения"),
            "Lab 7", wxICON_ERROR | wxOK, this);
        return;
    }

    m_scaler.SetBaseImage(img);

    if (m_originalView) {
        m_originalView->SetImage(img);
        m_originalView->SetZoom(1.0);
    }

    UpdateScaledImage();
}

void MainFrame::OnTestShapes(wxCommandEvent& WXUNUSED(event)) {
    wxImage img = GenerateImageFromShapes();
    m_scaler.SetBaseImage(img);

    if (m_originalView) {
        m_originalView->SetImage(img);
        m_originalView->SetZoom(1.0);
    }

    UpdateScaledImage();
}

void MainFrame::OnScaleChanged(wxCommandEvent& WXUNUSED(event)) {
    const int v = m_scaleSlider->GetValue();
    m_scaleLabel->SetLabel(wxString::Format(wxString::FromUTF8(u8"Масштаб (%d%%)"), v));
    UpdateScaledImage();
}

void MainFrame::OnMethodChanged(wxCommandEvent& WXUNUSED(event)) {
    UpdateScaledImage();
}

void MainFrame::UpdateScaledImage() {
    if (!m_scaler.HasBaseImage()) return;

    const wxString method = m_methodChoice->GetStringSelection();
    const int scale = m_scaleSlider->GetValue();

    m_scaler.UpdateScale(method, scale);

    if (m_scaledView) {
        m_scaledView->SetImage(m_scaler.GetScaledImage());
    }
}

wxImage MainFrame::GenerateImageFromShapes() {
    const int width = 400;
    const int height = 400;

    wxBitmap bmp(width, height, 24);
    wxMemoryDC dc(bmp);

    dc.SetBackground(*wxWHITE_BRUSH);
    dc.Clear();

    const wxColour orange(255, 203, 101);

    dc.SetBrush(wxBrush(orange));
    dc.SetPen(wxPen(orange, 1));
    dc.DrawEllipse(50, 50, 100, 100);

    dc.SetBrush(*wxTRANSPARENT_BRUSH);
    dc.SetPen(wxPen(orange, 5));
    dc.DrawEllipse(200, 50, 150, 150);
    dc.DrawEllipse(220, 70, 110, 110);

    dc.SetPen(wxPen(*wxBLACK, 5));
    dc.DrawLine(0, 0, width, height);
    dc.DrawLine(width, 0, 0, height);

    dc.SetPen(wxPen(*wxBLACK, 3));
    for (int i = 0; i < 2; ++i) {
        dc.DrawLine(50, 250 + i * 15, 350, 250 + i * 15);
    }

    dc.SelectObject(wxNullBitmap);
    return bmp.ConvertToImage();
}

void MainFrame::OnSaveImage(wxCommandEvent& WXUNUSED(event)) {
    if (!m_scaler.HasBaseImage()) {
        wxMessageBox(wxString::FromUTF8(u8"Нет исходного изображения."),
            "Lab 7", wxICON_WARNING | wxOK, this);
        return;
    }

    const wxImage result = m_scaler.GetScaledImage();
    if (!result.IsOk()) {
        wxMessageBox(wxString::FromUTF8(u8"Нет результата для сохранения."),
            "Lab 7", wxICON_WARNING | wxOK, this);
        return;
    }

    wxFileDialog saveFileDialog(
        this,
        wxString::FromUTF8(u8"Сохранить изображение"),
        wxEmptyString,
        "result.png",
        "PNG (*.png)|*.png|JPEG (*.jpg;*.jpeg)|*.jpg;*.jpeg|BMP (*.bmp)|*.bmp",
        wxFD_SAVE | wxFD_OVERWRITE_PROMPT
    );

    if (saveFileDialog.ShowModal() != wxID_OK)
        return;

    const wxString path = saveFileDialog.GetPath();

    wxBitmapType type = wxBITMAP_TYPE_PNG;
    const wxString lower = path.Lower();
    if (lower.EndsWith(".jpg") || lower.EndsWith(".jpeg")) type = wxBITMAP_TYPE_JPEG;
    else if (lower.EndsWith(".bmp")) type = wxBITMAP_TYPE_BMP;

    if (!result.SaveFile(path, type)) {
        wxMessageBox(wxString::FromUTF8(u8"Не удалось сохранить файл."),
            "Lab 7", wxICON_ERROR | wxOK, this);
        return;
    }

    wxMessageBox(wxString::FromUTF8(u8"Сохранено успешно."),
        "Lab 7", wxICON_INFORMATION | wxOK, this);
}
