#pragma once
#include "core/Export.h"
#include "core/Filter.h"

namespace prisma {

/// Luminosité, contraste, saturation, gamma, opacité.
class PRISMA_EXPORT ColorCorrectionFilter : public Filter {
    Q_OBJECT
public:
    QString typeId() const override { return "color_correction"; }
    QString typeName() const override { return tr("Correction colorimétrique"); }
    PropertyDefs propertyDefs() const override;
    QImage apply(const QImage& in) override;
};

/// Suppression de fond (vert, bleu ou couleur libre) par distance dans le plan Cb/Cr.
class PRISMA_EXPORT ChromaKeyFilter : public Filter {
    Q_OBJECT
public:
    QString typeId() const override { return "chroma_key"; }
    QString typeName() const override { return tr("Fond vert (Chroma key)"); }
    PropertyDefs propertyDefs() const override;
    QImage apply(const QImage& in) override;
};

class PRISMA_EXPORT CropFilter : public Filter {
    Q_OBJECT
public:
    QString typeId() const override { return "crop"; }
    QString typeName() const override { return tr("Recadrage"); }
    PropertyDefs propertyDefs() const override;
    QImage apply(const QImage& in) override;
};

class PRISMA_EXPORT MirrorFilter : public Filter {
    Q_OBJECT
public:
    QString typeId() const override { return "mirror"; }
    QString typeName() const override { return tr("Miroir / Retournement"); }
    PropertyDefs propertyDefs() const override;
    QImage apply(const QImage& in) override;
};

} // namespace prisma
