#include "FilePicker.h"
#include "Session.h"
#include "TestMedia.h"
#include "Thumbnailer.h"

#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtQml/qqmlextensionplugin.h>
#include <QtTest>

Q_IMPORT_QML_PLUGIN(PlayfernPlugin)

// Checks the picture itself, in the real window with real OpenGL.
class RenderTests : public QObject
{
    Q_OBJECT

private slots:
    void videoAppears()
    {
        QStandardPaths::setTestModeEnabled(true);
        QQuickStyle::setStyle("Basic");
        QTemporaryDir folder;
        QVERIFY(makeClip(folder.path(), "clip.mkv"));

        PlaybackController player("null");
        Playlist list;
        Session session(&player, &list, folder.filePath("config"));
        FilePicker picker;
        Thumbnailer thumbnails;
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperties({
            {"playback", QVariant::fromValue(&player)}, {"playlist", QVariant::fromValue(&list)},
            {"session", QVariant::fromValue(&session)}, {"picker", QVariant::fromValue(&picker)},
            {"thumbnails", QVariant::fromValue(&thumbnails)}});
        engine.loadFromModule("Playfern", "Main");
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
        QVERIFY(window);
        // As from the command line: before the window has drawn anything.
        session.open({folder.filePath("clip.mkv")});

        // The clip is a colourful pattern and everything around it is grey.
        const auto colourful = [window] {
            const QImage image = window->grabWindow();
            return !image.isNull() && image.pixelColor(image.width() / 3, image.height() / 2).saturation() > 80;
        };
        QTRY_VERIFY_WITH_TIMEOUT(colourful(), 8000);
        QTRY_VERIFY(player.hasVideo());
        QTRY_VERIFY(player.state()->value("hwdec_current").isValid());
        qInfo() << "decoder:" << player.state()->value("hwdec_current").toString();

        QSignalSpy saved(&player, &PlaybackController::screenshotSaved);
        player.screenshot(true);
        QVERIFY(saved.wait(5000));
        const QString picture = saved.first().first().toString();
        QCOMPARE(QImage(picture).size(), QSize(640, 360));
        QFile::remove(picture);

        player.set("hwdec", "no");
        QTRY_COMPARE(player.state()->value("hwdec_current").toString(), "no");
        QTRY_VERIFY(colourful());
        player.setEqualizer({6, 5, 4, 2, 0, 0, 0, 0, 0, 0});
        player.stop();
        QTRY_VERIFY(!colourful());
        session.play(0);
        QTRY_VERIFY(colourful());
    }
};

int main(int argc, char **argv)
{
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
    QGuiApplication app(argc, argv);
    RenderTests tests;
    return QTest::qExec(&tests, argc, argv);
}
#include "render_tests.moc"
