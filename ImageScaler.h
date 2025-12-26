#pragma once

#include <wx/image.h>

class ImageScaler {
public:
    static constexpr const char* NEAREST_NEIGHBOR = "Интерполяция методом ближайшего соседа";
    static constexpr const char* BICUBIC          = "Бикубическая интерполяция";

    void SetBaseImage(const wxImage& image);

    const wxImage& GetScaledImage() const { return m_scaledImage; }
    bool HasBaseImage() const { return m_baseImage.IsOk(); }

    void UpdateScale(const wxString& method, int scalePercent);

private:
    wxImage m_baseImage;
    wxImage m_scaledImage;

private:
    wxImage ScaleNearest(int scalePercent) const;
    wxImage ScaleBicubic(int scalePercent) const;

    static int Clamp(int v, int lo, int hi);

    wxColour GetColorByBicubicFunction(double x, double y) const;
    static int BicubicFunction(const int ch[4][4], double x, double y);
};
