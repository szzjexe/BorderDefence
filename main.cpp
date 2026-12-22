#include <QApplication>
#include <QFont>

#include "ui/GameWidget.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("BorderGuard"));
    app.setApplicationDisplayName(QStringLiteral("边境戍卫"));

    QFont font(QStringLiteral("Microsoft YaHei"));
    font.setPixelSize(13);
    app.setFont(font);

    GameWidget widget;
    widget.show();

    return app.exec();
}
