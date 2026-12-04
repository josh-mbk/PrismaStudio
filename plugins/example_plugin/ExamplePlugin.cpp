#include "ExamplePlugin.h"
#include <QDateTime>
#include <QFontMetrics>
#include <QPainter>
#include <QTimer>

using namespace prisma;

namespace {

/// Source dynamique : affiche l'heure et se met à jour chaque seconde.
class ClockSource : public Source {
    Q_OBJECT
public:
    ClockSource() {
        connect(&m_timer, &QTimer::timeout, this, &ClockSource::render);
        m_timer.start(1000);
    }
    QString typeId() const override { return "example.clock"; }
    QString typeName() const override { return tr("Horloge"); }
    PropertyDefs propertyDefs() const override {
        return {PropertyDef::text("format", tr("Format (ex. HH:mm:ss)"), "HH:mm:ss"),
                PropertyDef::integer("size", tr("Taille (px)"), 96, 8, 800),
                PropertyDef::color("color", tr("Couleur"), "#ffffffff")};
    }
protected:
    void propsChanged() override { render(); }
private:
    void render() {
        QFont font;
        font.setPixelSize(prop("size").toInt());
        font.setBold(true);
        const QString text = QDateTime::currentDateTime().toString(prop("format").toString());
        const QFontMetrics fm(font);
        const QSize sz = fm.boundingRect(text).size() + QSize(24, 16);
        QImage img(sz, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
        QPainter p(&img);
        p.setFont(font);
        p.setPen(QColor(prop("color").toString()));
        p.drawText(img.rect(), Qt::AlignCenter, text);
        p.end();
        setFrame(img);
    }
    QTimer m_timer;
};

/// Filtre : inverse les couleurs.
class InvertFilter : public Filter {
    Q_OBJECT
public:
    QString typeId() const override { return "example.invert"; }
    QString typeName() const override { return tr("Inversion des couleurs"); }
    QImage apply(const QImage& in) override {
        QImage out = in.convertToFormat(QImage::Format_ARGB32);
        out.invertPixels(QImage::InvertRgb);
        return out;
    }
};

} // namespace

void ExamplePlugin::registerTypes(Registry& registry) {
    registry.registerSource("example.clock", tr("Horloge (plugin)"), [] { return new ClockSource; });
    registry.registerFilter("example.invert", tr("Inversion des couleurs (plugin)"), [] { return new InvertFilter; });
}

void ExamplePlugin::initialize(PluginHost* host) {
    host->addMenuAction(tr("Exemple"), tr("Dire bonjour"), [host] {
        host->showMessage(QObject::tr("Plugin d'exemple"), QObject::tr("Bonjour depuis un plugin Prisma Studio !"));
    });
}

#include "ExamplePlugin.moc"
