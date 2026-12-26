#include "PlaybackController.h"
#include "Thumbnailer.h"

#include <QElapsedTimer>
#include <QFileInfo>
#include <QGuiApplication>
#include <QSignalSpy>
#include <QTest>
#include <QTextStream>

// Plays a moment of each file, seeks, and decodes a picture from it, then
// prints what happened. Finishing at all is the test for damaged files.
int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QTextStream out(stdout);
    PlaybackController player("null");
    Thumbnailer thumbnails;
    const QStringList files = app.arguments().mid(1);
    for (const QString &file : files) {
        QSignalSpy failed(&player, &PlaybackController::loadFailed);
        QSignalSpy pictures(&thumbnails, &Thumbnailer::imageChanged);
        QElapsedTimer timer;
        timer.start();
        player.load(QFileInfo(file).absoluteFilePath());
        while (timer.elapsed() < 3000 && failed.isEmpty() && player.position() < 0.15)
            QTest::qWait(10);
        const double played = player.position();
        const bool video = player.hasVideo();
        if (failed.isEmpty()) {
            if (player.duration() > 0)
                player.seek(player.duration() / 2);
            if (video) {
                thumbnails.request(QFileInfo(file).absoluteFilePath(), qMax(0.0, player.duration() / 2));
                QTest::qWait(20);
                while (timer.elapsed() < 5000 && pictures.isEmpty())
                    QTest::qWait(10);
            }
        }
        out << (failed.isEmpty() ? "ok    " : "failed") << "  played=" << QString::number(played, 'f', 2)
            << " length=" << QString::number(player.duration(), 'f', 2) << " video=" << video
            << " picture=" << !pictures.isEmpty() << " ms=" << timer.elapsed() << "  " << QFileInfo(file).fileName() << Qt::endl;
        player.stop();
    }
}
