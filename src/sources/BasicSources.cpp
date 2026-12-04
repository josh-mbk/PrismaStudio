#include "sources/BuiltinSources.h"
#include <QColor>
#include <QFontMetrics>
#include <QPainter>

namespace prisma {

// ---------------- ColorSource ----------------
PropertyDefs ColorSource::propertyDefs() const {
    return {PropertyDef::color("color", tr("Couleur"), "#ff1e1e2e"),
            PropertyDef::integer("width", tr("Largeur"), 1920, 1, 16384),
            PropertyDef::integer("height", tr("Hauteur"), 1080, 1, 16384)};
}

void ColorSource::propsChanged() {
    QImage img(qMax(1, prop("width").toInt()), qMax(1, prop("height").toInt()),
               QImage::Format_ARGB32_Premultiplied);
    img.fill(QColor(prop("color").toString()));
    setFrame(img);
}

// ---------------- ImageSource ----------------
PropertyDefs ImageSource::propertyDefs() const {
    return {PropertyDef::file("file", tr("Fichier image"),
                              tr("Images (*.png *.jpg *.jpeg *.bmp *.webp *.gif *.tif *.tiff)"))};
}

void ImageSource::propsChanged() {
    const QString file = prop("file").toString();
    setFrame(file.isEmpty() ? QImage() : QImage(file));
}

// ---------------- TextSource ----------------
PropertyDefs TextSource::propertyDefs() const {
    return {PropertyDef::multiline("text", tr("Texte"), tr("Prisma Studio")),
            PropertyDef::font("font", tr("Police"), "Sans Serif"),
            PropertyDef::integer("size", tr("Taille (px)"), 64, 6, 1000),
            PropertyDef::boolean("bold", tr("Gras"), true),
            PropertyDef::boolean("italic", tr("Italique"), false),
            PropertyDef::color("color", tr("Couleur du texte"), "#ffffffff"),
            PropertyDef::color("background", tr("Couleur de fond"), "#00000000"),
            PropertyDef::integer("padding", tr("Marge intérieure"), 12, 0, 500)};
}

void TextSource::propsChanged() {
    QFont font(prop("font").toString());
    font.setPixelSize(qMax(6, prop("size").toInt()));
    font.setBold(prop("bold").toBool());
    font.setItalic(prop("italic").toBool());

    const QString text = prop("text").toString();
    const int pad = prop("padding").toInt();
    const QFontMetrics fm(font);
    const QRect box = fm.boundingRect(QRect(0, 0, 8000, 8000), Qt::AlignLeft, text.isEmpty() ? " " : text);

    QImage img(box.width() + 2 * pad, box.height() + 2 * pad, QImage::Format_ARGB32_Premultiplied);
    img.fill(QColor(prop("background").toString()));
    QPainter p(&img);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    p.setFont(font);
    p.setPen(QColor(prop("color").toString()));
    p.drawText(QRect(pad, pad, box.width(), box.height()), Qt::AlignLeft, text);
    p.end();
    setFrame(img);
}

} // namespace prisma
