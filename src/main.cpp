#include "DesktopIntegration.h"
#include "FilePicker.h"
#include "Thumbnailer.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(KlyroPlugin)

int main(int argc, char **argv)
{
    // The video surface draws with OpenGL, so the interface has to as well.
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("klyro"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Klyro"));
    QGuiApplication::setApplicationVersion(QStringLiteral(KLYRO_VERSION));
    QGuiApplication::setDesktopFileName(QStringLiteral("klyro"));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/klyro.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("A media player for Linux"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument(QStringLiteral("media"),
                                 QStringLiteral("Files, folders, playlists or web addresses"),
                                 QStringLiteral("[media...]"));
    parser.process(app);

    // Destroyed in reverse: the window, and with it the video renderer, has to
    // go before the player it draws from.
    PlaybackController playback;
    if (!playback.available()) {
        qCritical("Klyro could not start libmpv");
        return 1;
    }
    Playlist playlist;
    Session session(&playback, &playlist, QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation));
    DesktopIntegration desktop(&playback, &playlist, &session);
    FilePicker picker;
    Thumbnailer thumbnails;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperties({
        {QStringLiteral("playback"), QVariant::fromValue(&playback)},
        {QStringLiteral("playlist"), QVariant::fromValue(&playlist)},
        {QStringLiteral("session"), QVariant::fromValue(&session)},
        {QStringLiteral("picker"), QVariant::fromValue(&picker)},
        {QStringLiteral("thumbnails"), QVariant::fromValue(&thumbnails)},
    });
    engine.loadFromModule("Klyro", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    QObject::connect(&desktop, &DesktopIntegration::raiseRequested, window, [window] {
        window->show();
        window->raise();
        window->requestActivate();
    });
    QObject::connect(&desktop, &DesktopIntegration::quitRequested, window, &QWindow::close);

    if (!parser.positionalArguments().isEmpty())
        session.open(parser.positionalArguments());

    return app.exec();
}
