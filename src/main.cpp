#include "PlaybackController.h"
#include "MpvVideoItem.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlEngine>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("Klyro"));
    QGuiApplication::setApplicationName(QStringLiteral("Klyro"));

    PlaybackController playback;
    if (argc > 1)
        playback.open(argv[1]);

    qmlRegisterType<MpvVideoItem>("Klyro", 1, 0, "MpvVideoItem");

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("playback"), &playback);
    engine.loadFromModule("Klyro", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
