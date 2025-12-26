#pragma once
#include <wx/wx.h>
#include <wx/scrolwin.h>

class ImageView : public wxScrolledWindow {
public:
    explicit ImageView(wxWindow* parent);

    void SetImage(const wxImage& img);
    bool HasImage() const { return m_img.IsOk(); }

    void SetZoom(double z);
    double GetZoom() const { return m_zoom; }

    void SetViewQuality(wxImageResizeQuality q);

private:
    void UpdateCache();
    void OnPaint(wxPaintEvent& e);
    void OnMouseWheel(wxMouseEvent& e);
    wxImageResizeQuality m_quality = wxIMAGE_QUALITY_NEAREST;

private:
    wxImage  m_img;
    wxBitmap m_cachedBmp;
    double   m_zoom = 1.0;
    double   m_cachedZoom = -1.0;

    wxDECLARE_EVENT_TABLE();
};
