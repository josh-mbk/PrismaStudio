#include "core/Registry.h"
#include "ui/MainWindow.h"
#include <QApplication>
#include <QPalette>
#include <QStyleFactory>

static void applyDarkTheme(QApplication& app) {
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette p;
    const QColor base(30, 30, 36), alt(40, 40, 48), text(230, 230, 235), accent(255, 60, 90);
    p.setColor(QPalette::Window, alt);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, base);
    p.setColor(QPalette::AlternateBase, alt);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, QColor(52, 52, 62));
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::ToolTipBase, base);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::Highlight, accent);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Disabled, QPalette::Text, QColor(120, 120, 130));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(120, 120, 130));
    app.setPalette(p);
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("PrismaStudio");
    QApplication::setOrganizationName("PrismaStudio");
    QApplication::setApplicationVersion(PRISMA_VERSION);
    applyDarkTheme(app);

    prisma::registerBuiltinTypes(prisma::Registry::instance());

    MainWindow window;
    window.show();
    return app.exec();
}
