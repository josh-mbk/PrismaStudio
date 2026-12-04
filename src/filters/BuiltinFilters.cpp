#include "filters/BuiltinFilters.h"
#include <QColor>
#include <QTransform>
#include <algorithm>
#include <cmath>

namespace prisma {

namespace {
inline int clamp255(double v) { return int(std::clamp(v, 0.0, 255.0) + 0.5); }
}

// ---------------- Correction colorimétrique ----------------
PropertyDefs ColorCorrectionFilter::propertyDefs() const {
    return {PropertyDef::real("brightness", tr("Luminosité"), 0.0, -1.0, 1.0),
            PropertyDef::real("contrast", tr("Contraste"), 1.0, 0.0, 3.0),
            PropertyDef::real("saturation", tr("Saturation"), 1.0, 0.0, 3.0),
            PropertyDef::real("gamma", tr("Gamma"), 1.0, 0.1, 3.0),
            PropertyDef::real("opacity", tr("Opacité"), 1.0, 0.0, 1.0)};
}

QImage ColorCorrectionFilter::apply(const QImage& in) {
    const double br = prop("brightness").toDouble(), ct = prop("contrast").toDouble();
    const double sat = prop("saturation").toDouble(), gm = std::max(0.01, prop("gamma").toDouble());
    const double op = prop("opacity").toDouble();
    auto is = [](double a, double b) { return std::abs(a - b) < 1e-6; };
    if (is(br, 0) && is(ct, 1) && is(sat, 1) && is(gm, 1) && is(op, 1))
        return in;

    uchar lut[256];
    for (int i = 0; i < 256; ++i) {
        double v = std::pow(i / 255.0, 1.0 / gm);
        v = (v - 0.5) * ct + 0.5 + br;
        lut[i] = uchar(clamp255(v * 255.0));
    }

    QImage out = in.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < out.height(); ++y) {
        QRgb* px = reinterpret_cast<QRgb*>(out.scanLine(y));
        for (int x = 0; x < out.width(); ++x) {
            double r = lut[qRed(px[x])], g = lut[qGreen(px[x])], b = lut[qBlue(px[x])];
            if (!is(sat, 1)) {
                const double l = 0.299 * r + 0.587 * g + 0.114 * b;
                r = l + (r - l) * sat;
                g = l + (g - l) * sat;
                b = l + (b - l) * sat;
            }
            px[x] = qRgba(clamp255(r), clamp255(g), clamp255(b), clamp255(qAlpha(px[x]) * op));
        }
    }
    return out;
}

// ---------------- Chroma key ----------------
PropertyDefs ChromaKeyFilter::propertyDefs() const {
    return {PropertyDef::color("key_color", tr("Couleur à supprimer"), "#ff00ff00"),
            PropertyDef::integer("similarity", tr("Similarité"), 40, 0, 100),
            PropertyDef::integer("smoothness", tr("Adoucissement"), 10, 1, 100),
            PropertyDef::integer("spill", tr("Réduction des reflets (spill)"), 50, 0, 100)};
}

QImage ChromaKeyFilter::apply(const QImage& in) {
    const QColor key(prop("key_color").toString());
    auto cbcr = [](float r, float g, float b, float& cb, float& cr) {
        cb = -0.168736f * r - 0.331264f * g + 0.5f * b;
        cr = 0.5f * r - 0.418688f * g - 0.081312f * b;
    };
    float kcb, kcr;
    cbcr(key.redF(), key.greenF(), key.blueF(), kcb, kcr);
    const float sim = prop("similarity").toInt() / 200.0f;                       // 0 .. 0.5
    const float smooth = std::max(0.001f, prop("smoothness").toInt() / 200.0f);  // largeur du dégradé
    const float spill = prop("spill").toInt() / 100.0f;
    const int dominant = (key.green() >= key.red() && key.green() >= key.blue()) ? 1
                         : (key.blue() >= key.red() ? 2 : 0);

    QImage out = in.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < out.height(); ++y) {
        QRgb* px = reinterpret_cast<QRgb*>(out.scanLine(y));
        for (int x = 0; x < out.width(); ++x) {
            float c[3] = {qRed(px[x]) / 255.0f, qGreen(px[x]) / 255.0f, qBlue(px[x]) / 255.0f};
            float cb, cr;
            cbcr(c[0], c[1], c[2], cb, cr);
            const float d = std::sqrt((cb - kcb) * (cb - kcb) + (cr - kcr) * (cr - kcr));
            const float a = std::clamp((d - sim) / smooth, 0.0f, 1.0f);
            if (a > 0.0f && spill > 0.0f) {
                const float other = (c[0] + c[1] + c[2] - c[dominant]) * 0.5f;
                if (c[dominant] > other)
                    c[dominant] += (other - c[dominant]) * spill;
            }
            px[x] = qRgba(clamp255(c[0] * 255), clamp255(c[1] * 255), clamp255(c[2] * 255),
                          clamp255(qAlpha(px[x]) * a));
        }
    }
    return out;
}

// ---------------- Recadrage ----------------
PropertyDefs CropFilter::propertyDefs() const {
    return {PropertyDef::integer("left", tr("Gauche (px)"), 0, 0, 8192),
            PropertyDef::integer("right", tr("Droite (px)"), 0, 0, 8192),
            PropertyDef::integer("top", tr("Haut (px)"), 0, 0, 8192),
            PropertyDef::integer("bottom", tr("Bas (px)"), 0, 0, 8192)};
}

QImage CropFilter::apply(const QImage& in) {
    const int l = prop("left").toInt(), r = prop("right").toInt();
    const int t = prop("top").toInt(), b = prop("bottom").toInt();
    if (!l && !r && !t && !b)
        return in;
    const QRect rect(l, t, in.width() - l - r, in.height() - t - b);
    return rect.isValid() && rect.width() > 0 && rect.height() > 0 ? in.copy(rect) : in;
}

// ---------------- Miroir ----------------
PropertyDefs MirrorFilter::propertyDefs() const {
    return {PropertyDef::boolean("horizontal", tr("Miroir horizontal"), true),
            PropertyDef::boolean("vertical", tr("Miroir vertical"), false)};
}

QImage MirrorFilter::apply(const QImage& in) {
    const bool h = prop("horizontal").toBool(), v = prop("vertical").toBool();
    if (!h && !v)
        return in;
    return in.transformed(QTransform::fromScale(h ? -1 : 1, v ? -1 : 1));
}

} // namespace prisma
