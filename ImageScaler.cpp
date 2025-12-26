#include "ImageScaler.h"


#include <wx/colour.h>
#include <algorithm>
#include <cmath>

void ImageScaler::SetBaseImage(const wxImage& image) {
    m_baseImage = image.Copy();
    m_scaledImage = wxImage();
}

void ImageScaler::UpdateScale(const wxString& method, int scalePercent) {
    if (!m_baseImage.IsOk()) return;

    if (method == NEAREST_NEIGHBOR) {
        m_scaledImage = ScaleNearest(scalePercent);
    } else if (method == BICUBIC) {
        m_scaledImage = ScaleBicubic(scalePercent);
    } else {
        m_scaledImage = ScaleNearest(scalePercent);
    }
}

int ImageScaler::Clamp(int v, int lo, int hi) {
    return std::max(lo, std::min(v, hi));
}

wxImage ImageScaler::ScaleNearest(int scalePercent) const {
    if (!m_baseImage.IsOk()) return wxImage();

    if (scalePercent == 0) {
        return m_baseImage.Copy();
    }

    const double scaleFactor = static_cast<double>(scalePercent) / 100.0;

    const int srcW = m_baseImage.GetWidth();
    const int srcH = m_baseImage.GetHeight();

    int dstW = static_cast<int>(srcW * scaleFactor);
    int dstH = static_cast<int>(srcH * scaleFactor);

    dstW = std::max(1, dstW);
    dstH = std::max(1, dstH);

    wxImage dst(dstW, dstH, false);

    const unsigned char* srcData = m_baseImage.GetData();
    unsigned char* dstData = dst.GetData();

    const bool hasAlpha = m_baseImage.HasAlpha();
    const unsigned char* srcAlpha = hasAlpha ? m_baseImage.GetAlpha() : nullptr;
    unsigned char* dstAlpha = nullptr;
    if (hasAlpha) {
        dst.InitAlpha();
        dstAlpha = dst.GetAlpha();
    }

    for (int y = 0; y < dstH; ++y) {
        for (int x = 0; x < dstW; ++x) {
            int baseX = static_cast<int>(x / scaleFactor);
            int baseY = static_cast<int>(y / scaleFactor);

            baseX = Clamp(baseX, 0, srcW - 1);
            baseY = Clamp(baseY, 0, srcH - 1);

            const int srcIdx = (baseY * srcW + baseX) * 3;
            const int dstIdx = (y * dstW + x) * 3;

            dstData[dstIdx + 0] = srcData[srcIdx + 0];
            dstData[dstIdx + 1] = srcData[srcIdx + 1];
            dstData[dstIdx + 2] = srcData[srcIdx + 2];

            if (hasAlpha) {
                dstAlpha[y * dstW + x] = srcAlpha[baseY * srcW + baseX];
            }
        }
    }

    return dst;
}

wxColour ImageScaler::GetColorByBicubicFunction(double x, double y) const {
    const int srcW = m_baseImage.GetWidth();
    const int srcH = m_baseImage.GetHeight();

    const double relativeX = x - std::floor(x);
    const double relativeY = y - std::floor(y);

    int reds[4][4] = {};
    int greens[4][4] = {};
    int blues[4][4] = {};

    const unsigned char* srcData = m_baseImage.GetData();

    const int xi = static_cast<int>(x);
    const int yi = static_cast<int>(y);

    for (int i = -1; i <= 2; ++i) {
        for (int j = -1; j <= 2; ++j) {
            const int px = Clamp(xi + j, 0, srcW - 1);
            const int py = Clamp(yi + i, 0, srcH - 1);

            const int idx = (py * srcW + px) * 3;
            const unsigned char r = srcData[idx + 0];
            const unsigned char g = srcData[idx + 1];
            const unsigned char b = srcData[idx + 2];

            reds[i + 1][j + 1] = static_cast<int>(r);
            greens[i + 1][j + 1] = static_cast<int>(g);
            blues[i + 1][j + 1] = static_cast<int>(b);
        }
    }

    int r = Clamp(BicubicFunction(reds, relativeX, relativeY), 0, 255);
    int g = Clamp(BicubicFunction(greens, relativeX, relativeY), 0, 255);
    int b = Clamp(BicubicFunction(blues, relativeX, relativeY), 0, 255);

    return wxColour(static_cast<unsigned char>(r), static_cast<unsigned char>(g), static_cast<unsigned char>(b));
}

int ImageScaler::BicubicFunction(const int ch[4][4], double x, double y) {
    const double b1  = (1.0 / 4.0)  * (x - 1) * (x - 2) * (x + 1) * (y - 1) * (y - 2) * (y + 1);
    const double b2  = (-1.0 / 4.0) * x * (x + 1) * (x - 2) * (y - 1) * (y - 2) * (y + 1);
    const double b3  = (-1.0 / 4.0) * y * (x - 1) * (x - 2) * (x + 1) * (y - 2) * (y + 1);
    const double b4  = (1.0 / 4.0)  * x * y * (x - 2) * (x + 1) * (y - 2) * (y + 1);
    const double b5  = (-1.0 / 12.0) * x * (x - 1) * (x - 2) * (y - 1) * (y - 2) * (y + 1);
    const double b6  = (-1.0 / 12.0) * y * (x - 1) * (x - 2) * (x + 1) * (y - 1) * (y - 2);
    const double b7  = (1.0 / 12.0)  * x * y * (x - 1) * (x - 2) * (y - 2) * (y + 1);
    const double b8  = (1.0 / 12.0)  * x * y * (x - 2) * (x + 1) * (y - 1) * (y - 2);
    const double b9  = (1.0 / 12.0)  * x * (x - 1) * (x + 1) * (y - 1) * (y - 2) * (y + 1);
    const double b10 = (1.0 / 12.0)  * y * (x - 1) * (x + 1) * (x - 2) * (y - 1) * (y + 1);
    const double b11 = (1.0 / 36.0)  * x * y * (x - 1) * (x - 2) * (y - 1) * (y - 2);
    const double b12 = (-1.0 / 12.0) * x * y * (x - 1) * (x + 1) * (y - 2) * (y + 1);
    const double b13 = (-1.0 / 12.0) * x * y * (x + 1) * (x - 2) * (y - 1) * (y + 1);
    const double b14 = (-1.0 / 36.0) * x * y * (x - 1) * (x + 1) * (y - 1) * (y - 2);
    const double b15 = (-1.0 / 36.0) * x * y * (x - 1) * (x - 2) * (y - 1) * (y + 1);
    const double b16 = (1.0 / 36.0)  * x * y * (x - 1) * (x + 1) * (y - 1) * (y + 1);

    const double v =
        b1  * ch[1][1] + b2  * ch[1][2] + b3  * ch[2][1] + b4  * ch[2][2] +
        b5  * ch[1][0] + b6  * ch[0][1] + b7  * ch[2][0] + b8  * ch[0][2] +
        b9  * ch[1][3] + b10 * ch[3][1] + b11 * ch[0][0] + b12 * ch[2][3] +
        b13 * ch[3][2] + b14 * ch[0][3] + b15 * ch[3][0] + b16 * ch[3][3];

    return static_cast<int>(v);
}

wxImage ImageScaler::ScaleBicubic(int scalePercent) const {
    if (!m_baseImage.IsOk()) return wxImage();

    if (scalePercent == 0) {
        return m_baseImage.Copy();
    }

    const double scaleFactor = static_cast<double>(scalePercent) / 100.0;

    const int srcW = m_baseImage.GetWidth();
    const int srcH = m_baseImage.GetHeight();

    int dstW = static_cast<int>(srcW * scaleFactor);
    int dstH = static_cast<int>(srcH * scaleFactor);
    dstW = std::max(1, dstW);
    dstH = std::max(1, dstH);

    wxImage dst(dstW, dstH, false);

    unsigned char* dstData = dst.GetData();


    const bool hasAlpha = m_baseImage.HasAlpha();
    unsigned char* dstAlpha = nullptr;
    if (hasAlpha) {
        dst.InitAlpha();
        dstAlpha = dst.GetAlpha();
    }

    for (int y = 0; y < dstH; ++y) {
        for (int x = 0; x < dstW; ++x) {
            const double baseX = x / scaleFactor;
            const double baseY = y / scaleFactor;

            const wxColour c = GetColorByBicubicFunction(baseX, baseY);

            const int idx = (y * dstW + x) * 3;
            dstData[idx + 0] = c.Red();
            dstData[idx + 1] = c.Green();
            dstData[idx + 2] = c.Blue();

            if (hasAlpha) {
                dstAlpha[y * dstW + x] = 255;
            }
        }
    }

    return dst;
}
