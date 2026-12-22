// Colours: ICC profiles with skcms, CICP (the colour numbers of AVIF and HEIC files, also HDR) with our own few formulas, alpha.
#include "imageformats.h"

#include "skcms.h"

#include <algorithm>
#include <cmath>

namespace gmif::detail
{

bool iccIsSrgb(const std::uint8_t* icc, std::size_t n)
{
    skcms_ICCProfile p;
    if (!icc || !n || !skcms_Parse(icc, n, &p))
        return true; // nothing we understand: leave the pixels alone
    return skcms_ApproximatelyEqualProfiles(&p, skcms_sRGB_profile());
}

bool iccToSrgb(const std::uint8_t* icc, std::size_t n, std::uint8_t* rgba, std::size_t pixels)
{
    skcms_ICCProfile p;
    if (!icc || !n || !skcms_Parse(icc, n, &p) || p.data_color_space != skcms_Signature_RGB)
        return false;
    return skcms_Transform(rgba, skcms_PixelFormat_RGBA_8888, skcms_AlphaFormat_Unpremul, &p, rgba, skcms_PixelFormat_RGBA_8888,
                           skcms_AlphaFormat_Unpremul, skcms_sRGB_profile(), pixels);
}

namespace
{
// CICP colour primaries (ITU-T H.273): red, green, blue, white as x, y
bool primariesOf(int code, double xy[8])
{
    static const double d65[2] = {0.3127, 0.3290};
    auto set = [&](double rx, double ry, double gx, double gy, double bx, double by, double wx, double wy) {
        const double v[8] = {rx, ry, gx, gy, bx, by, wx, wy};
        std::copy(v, v + 8, xy);
        return true;
    };
    switch (code)
    {
    case 1:
    case 2: return set(0.64, 0.33, 0.30, 0.60, 0.15, 0.06, d65[0], d65[1]);
    case 4: return set(0.67, 0.33, 0.21, 0.71, 0.14, 0.08, 0.310, 0.316);
    case 5: return set(0.64, 0.33, 0.29, 0.60, 0.15, 0.06, d65[0], d65[1]);
    case 6:
    case 7: return set(0.630, 0.340, 0.310, 0.595, 0.155, 0.070, d65[0], d65[1]);
    case 8: return set(0.681, 0.319, 0.243, 0.692, 0.145, 0.049, 0.310, 0.316);
    case 9: return set(0.708, 0.292, 0.170, 0.797, 0.131, 0.046, d65[0], d65[1]);
    case 11: return set(0.680, 0.320, 0.265, 0.690, 0.150, 0.060, 0.314, 0.351);
    case 12: return set(0.680, 0.320, 0.265, 0.690, 0.150, 0.060, d65[0], d65[1]);
    case 22: return set(0.630, 0.340, 0.295, 0.605, 0.155, 0.077, d65[0], d65[1]);
    default: return false;
    }
}

// RGB -> XYZ matrix of a set of primaries (row major)
void toXyz(const double xy[8], double m[9])
{
    double P[9], S[3];
    for (int i = 0; i < 3; ++i)
    {
        const double x = xy[i * 2], y = xy[i * 2 + 1];
        P[0 * 3 + i] = x / y;
        P[1 * 3 + i] = 1.0;
        P[2 * 3 + i] = (1 - x - y) / y;
    }
    const double W[3] = {xy[6] / xy[7], 1.0, (1 - xy[6] - xy[7]) / xy[7]};
    // S = P^-1 W
    const double det = P[0] * (P[4] * P[8] - P[5] * P[7]) - P[1] * (P[3] * P[8] - P[5] * P[6]) + P[2] * (P[3] * P[7] - P[4] * P[6]);
    double inv[9] = {(P[4] * P[8] - P[5] * P[7]) / det, (P[2] * P[7] - P[1] * P[8]) / det, (P[1] * P[5] - P[2] * P[4]) / det,
                     (P[5] * P[6] - P[3] * P[8]) / det, (P[0] * P[8] - P[2] * P[6]) / det, (P[2] * P[3] - P[0] * P[5]) / det,
                     (P[3] * P[7] - P[4] * P[6]) / det, (P[1] * P[6] - P[0] * P[7]) / det, (P[0] * P[4] - P[1] * P[3]) / det};
    for (int r = 0; r < 3; ++r)
        S[r] = inv[r * 3 + 0] * W[0] + inv[r * 3 + 1] * W[1] + inv[r * 3 + 2] * W[2];
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            m[r * 3 + c] = P[r * 3 + c] * S[c];
}

void invert(const double a[9], double out[9])
{
    const double det = a[0] * (a[4] * a[8] - a[5] * a[7]) - a[1] * (a[3] * a[8] - a[5] * a[6]) + a[2] * (a[3] * a[7] - a[4] * a[6]);
    const double v[9] = {(a[4] * a[8] - a[5] * a[7]) / det, (a[2] * a[7] - a[1] * a[8]) / det, (a[1] * a[5] - a[2] * a[4]) / det,
                         (a[5] * a[6] - a[3] * a[8]) / det, (a[0] * a[8] - a[2] * a[6]) / det, (a[2] * a[3] - a[0] * a[5]) / det,
                         (a[3] * a[7] - a[4] * a[6]) / det, (a[1] * a[6] - a[0] * a[7]) / det, (a[0] * a[4] - a[1] * a[3]) / det};
    std::copy(v, v + 9, out);
}

// The signal (0..1) -> light, where 1 = the white of a normal (SDR) picture. HDR goes above 1.
double toLinear(double v, int transfer)
{
    v = std::max(0.0, v);
    switch (transfer)
    {
    case 4: return std::pow(v, 2.2);
    case 5: return std::pow(v, 2.8);
    case 8: return v;
    case 7: return v < 0.0913 ? v / 4.0 : std::pow((v + 0.1115) / 1.1115, 1 / 0.45);
    case 16: // PQ: 10000 nits at 1; the white of SDR pictures is 203 nits
    {
        const double m1 = 0.1593017578125, m2 = 78.84375, c1 = 0.8359375, c2 = 18.8515625, c3 = 18.6875;
        const double p = std::pow(v, 1 / m2);
        return std::pow(std::max(p - c1, 0.0) / (c2 - c3 * p), 1 / m1) * 10000.0 / 203.0;
    }
    case 18: // HLG on a display of 1000 nits (system gamma 1.2); its reference white (75 %) is 203 nits
    {
        const double a = 0.17883277, b = 0.28466892, c = 0.55991073;
        const double e = v <= 0.5 ? v * v / 3.0 : (std::exp((v - c) / a) + b) / 12.0;
        return e * 1000.0 / 203.0; // the OOTF (luminance ^ 0.2) is applied after, on all three together
    }
    case 13:
    case 2:
    case 0:
    default: return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    case 1:
    case 6:
    case 14:
    case 15: return v < 0.081 ? v / 4.5 : std::pow((v + 0.099) / 1.099, 1 / 0.45);
    }
}

std::uint8_t toSrgb8(double v)
{
    v = std::min(1.0, std::max(0.0, v));
    const double s = v <= 0.0031308 ? v * 12.92 : 1.055 * std::pow(v, 1 / 2.4) - 0.055;
    return static_cast<std::uint8_t>(std::lround(s * 255.0));
}
} // namespace

bool cicpIsSrgb(int primaries, int transfer)
{
    const bool p = primaries == 1 || primaries == 2 || primaries == 0;
    const bool t = transfer == 13 || transfer == 2 || transfer == 0 || transfer == 1 || transfer == 6 || transfer == 14 || transfer == 15;
    return p && t;
}

void cicpToSrgb(const float* rgb, const std::uint8_t* alpha, int alphaStride, std::size_t pixels, int primaries, int transfer, std::uint8_t* out)
{
    double src[8], srgb[8];
    if (!primariesOf(primaries, src))
        primariesOf(1, src);
    primariesOf(1, srgb);
    double a[9], b[9], bi[9], m[9];
    toXyz(src, a);
    toXyz(srgb, b);
    invert(b, bi);
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            m[r * 3 + c] = bi[r * 3 + 0] * a[0 * 3 + c] + bi[r * 3 + 1] * a[1 * 3 + c] + bi[r * 3 + 2] * a[2 * 3 + c];
    const bool hdr = transfer == 16 || transfer == 18;
    for (std::size_t i = 0; i < pixels; ++i)
    {
        double l[3] = {toLinear(rgb[i * 3 + 0], transfer), toLinear(rgb[i * 3 + 1], transfer), toLinear(rgb[i * 3 + 2], transfer)};
        if (transfer == 18)
        {
            const double y = 0.2627 * l[0] + 0.6780 * l[1] + 0.0593 * l[2];
            const double g = y > 0 ? std::pow(y * 203.0 / 1000.0, 0.2) : 0.0;
            for (double& v : l)
                v *= g;
        }
        double o[3];
        for (int r = 0; r < 3; ++r)
            o[r] = m[r * 3 + 0] * l[0] + m[r * 3 + 1] * l[1] + m[r * 3 + 2] * l[2];
        if (hdr)
        {
            // Reinhard on the largest of the three, white at 4 (about 800 nits): keeps the hue, brightens nothing below SDR white much
            const double mx = std::max(o[0], std::max(o[1], o[2]));
            if (mx > 0)
            {
                const double w2 = 16.0;
                const double k = (1 + mx / w2) / (1 + mx);
                for (double& v : o)
                    v *= k;
            }
        }
        out[i * 4 + 0] = toSrgb8(o[0]);
        out[i * 4 + 1] = toSrgb8(o[1]);
        out[i * 4 + 2] = toSrgb8(o[2]);
        out[i * 4 + 3] = alpha ? alpha[i * std::size_t(alphaStride)] : 255;
    }
}

void premultiply(std::uint8_t* p, std::size_t pixels)
{
    for (std::size_t i = 0; i < pixels; ++i, p += 4)
    {
        const unsigned a = p[3];
        if (a == 255)
            continue;
        for (int c = 0; c < 3; ++c)
            p[c] = static_cast<std::uint8_t>((p[c] * a + 127) / 255);
    }
}

void unpremultiply(std::uint8_t* p, std::size_t pixels)
{
    for (std::size_t i = 0; i < pixels; ++i, p += 4)
    {
        const unsigned a = p[3];
        if (a == 255)
            continue;
        if (a == 0)
        {
            p[0] = p[1] = p[2] = 0;
            continue;
        }
        for (int c = 0; c < 3; ++c)
            p[c] = static_cast<std::uint8_t>(std::min(255u, (p[c] * 255u + a / 2) / a));
    }
}

} // namespace gmif::detail
