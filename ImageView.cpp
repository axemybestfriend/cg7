#include "ImageView.h"
#include <wx/dcbuffer.h>

wxBEGIN_EVENT_TABLE(ImageView, wxScrolledWindow)
EVT_PAINT(ImageView::OnPaint)
EVT_MOUSEWHEEL(ImageView::OnMouseWheel)
wxEND_EVENT_TABLE()

ImageView::ImageView(wxWindow* parent)
    : wxScrolledWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
        wxHSCROLL | wxVSCROLL | wxBORDER_SIMPLE)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetScrollRate(20, 20);
}

void ImageView::SetImage(const wxImage& img) {
    m_img = img;
    m_cachedZoom = -1.0;
    UpdateCache();
    Refresh();
}

void ImageView::SetViewQuality(wxImageResizeQuality q) {
    if (m_quality == q) return;
    m_quality = q;
    m_cachedZoom = -1.0;
    UpdateCache();
    Refresh();
}

void ImageView::SetZoom(double z) {
    if (!m_img.IsOk()) return;
    if (z < 0.10) z = 0.10;
    if (z > 8.00) z = 8.00;
    if (fabs(z - m_zoom) < 1e-9) return;

    m_zoom = z;
    UpdateCache();
    Refresh();
}

void ImageView::UpdateCache() {
    if (!m_img.IsOk()) {
        SetVirtualSize(0, 0);
        m_cachedBmp = wxBitmap();
        m_cachedZoom = -1.0;
        return;
    }

    if (fabs(m_cachedZoom - m_zoom) < 1e-9 && m_cachedBmp.IsOk())
        return;

    const int w = std::max(1, (int)std::lround(m_img.GetWidth() * m_zoom));
    const int h = std::max(1, (int)std::lround(m_img.GetHeight() * m_zoom));
    
    wxImage scaled = m_img.Scale(w, h, m_quality);
    m_cachedBmp = wxBitmap(scaled);
    m_cachedZoom = m_zoom;

    SetVirtualSize(w, h);
}

void ImageView::OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    dc.Clear();
    PrepareDC(dc);

    if (!m_cachedBmp.IsOk())
        return;

    dc.DrawBitmap(m_cachedBmp, 0, 0, false);
}

void ImageView::OnMouseWheel(wxMouseEvent& e) {
    if (e.ControlDown()) {
        // Ctrl + wheel = zoom
        const int rot = e.GetWheelRotation();
        const double factor = (rot > 0) ? 1.10 : 0.90;
        SetZoom(m_zoom * factor);
        return;
    }
    // обычная прокрутка
    e.Skip();
}
