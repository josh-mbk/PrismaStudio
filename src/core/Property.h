#pragma once
#include <QList>
#include <QPair>
#include <QString>
#include <QVariant>

namespace prisma {

/// Description d'une propriété éditable (source ou filtre).
/// L'interface génère automatiquement le formulaire à partir de ces définitions,
/// ce qui permet aux plugins de ne dépendre d'aucun code d'interface.
/// Les couleurs sont stockées en QString ("#AARRGGBB") pour rester sérialisables en JSON.
struct PropertyDef {
    enum class Type { Text, MultilineText, Int, Double, Bool, Color, File, Choice, Font };
    using Choices = QList<QPair<QString, QVariant>>;

    QString key;
    QString label;
    Type type = Type::Text;
    QVariant defaultValue;
    double min = 0, max = 100, step = 1;
    QString fileFilter;
    Choices choices;

    static PropertyDef text(const QString& k, const QString& l, const QString& def = {}) {
        return {k, l, Type::Text, def, 0, 0, 1, {}, {}};
    }
    static PropertyDef multiline(const QString& k, const QString& l, const QString& def = {}) {
        return {k, l, Type::MultilineText, def, 0, 0, 1, {}, {}};
    }
    static PropertyDef integer(const QString& k, const QString& l, int def, int mn, int mx) {
        return {k, l, Type::Int, def, double(mn), double(mx), 1, {}, {}};
    }
    static PropertyDef real(const QString& k, const QString& l, double def, double mn, double mx,
                            double st = 0.05) {
        return {k, l, Type::Double, def, mn, mx, st, {}, {}};
    }
    static PropertyDef boolean(const QString& k, const QString& l, bool def) {
        return {k, l, Type::Bool, def, 0, 1, 1, {}, {}};
    }
    static PropertyDef color(const QString& k, const QString& l, const QString& def) {
        return {k, l, Type::Color, def, 0, 0, 1, {}, {}};
    }
    static PropertyDef file(const QString& k, const QString& l, const QString& filter) {
        return {k, l, Type::File, QString(), 0, 0, 1, filter, {}};
    }
    static PropertyDef choice(const QString& k, const QString& l, const Choices& c,
                              const QVariant& def) {
        return {k, l, Type::Choice, def, 0, 0, 1, {}, c};
    }
    static PropertyDef font(const QString& k, const QString& l, const QString& def) {
        return {k, l, Type::Font, def, 0, 0, 1, {}, {}};
    }
};

using PropertyDefs = QList<PropertyDef>;

} // namespace prisma
