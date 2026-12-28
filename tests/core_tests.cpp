#include "Session.h"
#include "TestMedia.h"
#include "Thumbnailer.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

class CoreTests : public QObject
{
    Q_OBJECT

    QTemporaryDir m_media;

    static void touch(const QString &path)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY2(makeClip(m_media.path(), "episode 2.mkv"), "ffmpeg is needed to make the test clip");
        QVERIFY(QFile::copy(m_media.filePath("episode 2.mkv"), m_media.filePath("episode 10.mkv")));
        QVERIFY(QFile::copy(m_media.filePath("episode 2.mkv"), m_media.filePath("episode 1.mkv")));
    }

    // The player was called Klyro until 0.2.1.
    void settingsOfTheFormerNameAreKept()
    {
        QTemporaryDir config;
        const QString former = config.filePath("klyro");
        const QString folder = config.filePath("playfern");
        Session::adoptFolder(former, folder); // Nothing to take over.
        QVERIFY(!QFileInfo::exists(folder));

        const auto write = [](const QString &path, const QByteArray &text) {
            QFile file(path);
            return QDir().mkpath(QFileInfo(path).path()) && file.open(QIODevice::WriteOnly) && file.write(text) == text.size();
        };
        const auto read = [](const QString &path) {
            QFile file(path);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        QVERIFY(write(former + "/history.json", "old"));
        Session::adoptFolder(former, folder);
        QCOMPARE(read(folder + "/history.json"), QByteArray("old"));
        QVERIFY(!QFileInfo::exists(former));

        // What is there under the new name is never replaced.
        QVERIFY(write(former + "/history.json", "older"));
        Session::adoptFolder(former, folder);
        QCOMPARE(read(folder + "/history.json"), QByteArray("old"));
    }

    void playlistOrder()
    {
        const QStringList media = Playlist::folderMedia(m_media.path());
        QCOMPARE(media.size(), 3);
        QVERIFY(media[0].endsWith("episode 1.mkv"));
        QVERIFY(media[1].endsWith("episode 2.mkv"));
        QVERIFY(media[2].endsWith("episode 10.mkv"));
    }

    void playlistModes()
    {
        Playlist list;
        QCOMPARE(list.nextRow(true), -1);
        list.append({"/a.mkv", "/b.mkv", "/c.mkv"});
        list.setCurrent(2);
        QCOMPARE(list.nextRow(true), -1);
        list.setRepeat(Playlist::RepeatAll);
        QCOMPARE(list.nextRow(true), 0);
        list.setRepeat(Playlist::RepeatOne);
        QCOMPARE(list.nextRow(true), 2);
        QCOMPARE(list.nextRow(false), -1);
        list.setRepeat(Playlist::RepeatOff);

        // Shuffle plays everything exactly once.
        list.setCurrent(0);
        list.setShuffle(true);
        QSet<int> seen{0};
        for (int row = list.nextRow(true); row >= 0; row = list.nextRow(true)) {
            QVERIFY(!seen.contains(row));
            seen.insert(row);
            list.setCurrent(row);
        }
        QCOMPARE(seen.size(), 3);
    }

    void playlistEditingKeepsCurrent()
    {
        Playlist list;
        list.append({"/a.mkv", "/b.mkv", "/c.mkv", "/d.mkv"});
        list.setCurrent(1);
        list.move(3, 0);
        QCOMPARE(list.mediaAt(list.current()), "/b.mkv");
        list.move(2, 3);
        QCOMPARE(list.mediaAt(list.current()), "/b.mkv");
        list.remove(0);
        QCOMPARE(list.mediaAt(list.current()), "/b.mkv");
        list.sort();
        QCOMPARE(list.media(), (QStringList{"/a.mkv", "/b.mkv", "/c.mkv"}));
        QCOMPARE(list.current(), 1);
    }

    void addresses_data()
    {
        QTest::addColumn<QString>("address");
        QTest::addColumn<bool>("allowed");
        QTest::newRow("https") << "https://example.com/a.mp4" << true;
        QTest::newRow("http") << " http://example.com/live " << true;
        QTest::newRow("no host") << "https:///a.mp4" << false;
        QTest::newRow("path") << "/home/a.mp4" << false;
        QTest::newRow("file") << "file:///etc/passwd" << false;
        for (const char *scheme : {"av", "edl", "lavf", "memory", "fd", "smb", "ytdl", "javascript"})
            QTest::newRow(scheme) << QString(scheme) + "://host/x" << false;
    }
    void addresses()
    {
        QFETCH(QString, address);
        QFETCH(bool, allowed);
        QCOMPARE(Playlist::isWebAddress(address), allowed);
    }

    void m3u()
    {
        QTemporaryDir folder;
        touch(folder.filePath("one.mkv"));
        touch(folder.filePath("notes.txt"));
        QFile file(folder.filePath("list.m3u"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("#EXTM3U\r\none.mkv\r\nmissing.mkv\nnotes.txt\nedl://bad\nhttps://example.com/x.mp4\n");
        file.close();
        const QStringList media = Playlist::readM3u(file.fileName());
        QCOMPARE(media, (QStringList{folder.filePath("one.mkv"), "https://example.com/x.mp4"}));
        const QString copy = folder.filePath("copy.m3u8");
        QVERIFY(Playlist::writeM3u(copy, media));
        QCOMPARE(Playlist::readM3u(copy), media);
    }

    void history()
    {
        QTemporaryDir folder;
        const QString file = folder.filePath("sub/history.json");
        History history(file);
        history.setPosition("/a", 50, 100);
        history.setPosition("/start", 2, 100);
        history.setPosition("/end", 99, 100);
        QVERIFY(history.toggleBookmark("/a", 12));
        QVERIFY(history.toggleBookmark("/a", 5));
        QVERIFY(!history.toggleBookmark("/a", 12.4));
        QVERIFY(history.save());

        const History again(file);
        QCOMPARE(again.resumePosition("/a"), 50.0);
        QCOMPARE(again.resumePosition("/start"), 0.0);
        QCOMPARE(again.resumePosition("/end"), 0.0);
        QCOMPARE(again.bookmarks("/a"), QList<double>{5});
        QCOMPARE(QFile::permissions(file) & (QFile::ReadGroup | QFile::ReadOther), QFile::Permissions());
    }

    void damagedHistoryIsIgnored()
    {
        QTemporaryDir folder;
        QFile file(folder.filePath("history.json"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{not json");
        file.close();
        QVERIFY(History(file.fileName()).recent(5).isEmpty());
    }

    void playback()
    {
        PlaybackController player("null");
        QVERIFY(player.available());
        QSignalSpy loaded(&player, &PlaybackController::mediaLoaded);
        player.load(m_media.filePath("episode 1.mkv"), 5);
        QVERIFY(loaded.wait(5000));
        QTRY_VERIFY(player.duration() > 19);
        QTRY_VERIFY(player.position() >= 5);
        QVERIFY(player.hasVideo());
        QTRY_COMPARE(player.state()->value("track_list").toList().size(), 4);
        QTRY_COMPARE(player.state()->value("chapter_list").toList().size(), 2);
        QTRY_VERIFY(player.playing());

        player.togglePause();
        QTRY_VERIFY(!player.playing());
        player.seek(12);
        QTRY_VERIFY(qAbs(player.position() - 12) < 0.2);
        player.set("aid", 2);
        QTRY_VERIFY(player.state()->value("track_list").toList().at(2).toMap().value("selected").toBool());

        for (int i = 0; i < 5; ++i)
            player.adjust("speed", 0.1, 0.25, 4);
        QTRY_COMPARE(player.state()->value("speed").toDouble(), 1.5);

        player.setLoopStart();
        QTRY_VERIFY(player.state()->value("ab_loop_a").toDouble() > 11);
        player.clearLoop();
        QTRY_COMPARE(player.state()->value("ab_loop_a").toString(), "no");
        player.stop();
        QVERIFY(!player.hasMedia());
    }

    // mpv says nothing about a change undone before it could report it.
    void quickResetIsShown()
    {
        PlaybackController player("null");
        QTRY_COMPARE(player.state()->value("speed").toDouble(), 1.0);
        for (int i = 0; i < 50; ++i) {
            player.adjust("speed", 0.1, 0.25, 4);
            player.set("speed", 1);
            QTRY_COMPARE_WITH_TIMEOUT(player.state()->value("speed").toDouble(), 1.0, 1000);
        }
    }

    // The place in one file must never be reported, or saved, for another.
    void switchingFilesForgetsThePosition()
    {
        PlaybackController player("null");
        player.load(m_media.filePath("episode 1.mkv"), 15);
        QTRY_VERIFY(player.position() > 15);
        double highest = 0;
        connect(&player, &PlaybackController::positionChanged, this, [&] { highest = qMax(highest, player.position()); });
        for (int i = 0; i < 10; ++i) {
            player.load(m_media.filePath(i % 2 ? "episode 1.mkv" : "episode 2.mkv"));
            QTest::qWait(i * 12);
        }
        QTRY_VERIFY(player.position() > 0.3);
        QVERIFY2(highest < 5, qPrintable(QString::number(highest)));
        QTRY_VERIFY(player.duration() > 19);
    }

    void audioFiltersAreAccepted()
    {
        QTest::failOnWarning();
        PlaybackController player("null");
        player.load(m_media.filePath("episode 1.mkv"));
        QTRY_VERIFY(player.position() > 0.1);
        player.setEqualizer({6, 5, 4, 2, 0, 0, -3, 0, 0, 20});
        QCOMPARE(player.equalizer().last().toDouble(), 12.0);
        player.setNormalize(true);
        const double before = player.position();
        QTRY_VERIFY(player.position() > before + 0.5);
        // A rejected filter makes mpv drop the audio track.
        QVERIFY(!player.state()->value("audio_params").toMap().isEmpty());
    }

    void sessionPlaysFolderAndResumes()
    {
        QTemporaryDir config;
        {
            PlaybackController player("null");
            Playlist list;
            Session session(&player, &list, config.path());
            session.open({m_media.filePath("episode 2.mkv")});
            QCOMPARE(list.count(), 3);
            QCOMPARE(list.current(), 1);
            QTRY_VERIFY(player.position() > 0.1);
            player.setPaused(true);
            player.seek(9);
            QTRY_VERIFY(qAbs(player.position() - 9) < 0.2);
            player.set("volume", 63);
            QTRY_COMPARE(player.state()->value("volume").toInt(), 63);
            player.set("hwdec", "no");
            QTRY_COMPARE(player.state()->value("hwdec").toString(), "no");
            player.stop(); // Stopping keeps the place too.
        }
        PlaybackController player("null");
        Playlist list;
        Session session(&player, &list, config.path());
        QTRY_COMPARE(player.state()->value("volume").toInt(), 63);
        QTRY_COMPARE(player.state()->value("hwdec").toString(), "no");
        QCOMPARE(session.recent().size(), 1);
        session.open({m_media.filePath("episode 2.mkv")});
        QTRY_VERIFY(player.position() >= 8.8);

        // Reaching the end moves on to the next episode.
        QTRY_VERIFY(player.duration() > 19);
        player.seek(19.5);
        QTRY_COMPARE_WITH_TIMEOUT(list.current(), 2, 8000);
        QVERIFY(player.mediaPath().endsWith("episode 10.mkv"));
    }

    void droppedFilesWithOddNames()
    {
        QTemporaryDir folder;
        const QString odd = folder.filePath("50% #1 été.mkv");
        QVERIFY(QFile::copy(m_media.filePath("episode 1.mkv"), odd));
        PlaybackController player("null");
        Playlist list;
        Session session(&player, &list, folder.filePath("config"));
        session.addUrls({QUrl::fromLocalFile(odd), QUrl("https://example.com/a%20b.mp4"), QUrl("edl://x/y")});
        QCOMPARE(list.media(), (QStringList{odd, "https://example.com/a%20b.mp4"}));
    }

    void brokenFilesAreSkippedOnce()
    {
        QTemporaryDir folder;
        QStringList files;
        for (const char *name : {"a.mkv", "b.mkv"}) {
            QFile file(folder.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("this is not a video");
            files.append(file.fileName());
        }
        PlaybackController player("null");
        Playlist list;
        list.setRepeat(Playlist::RepeatAll);
        Session session(&player, &list, folder.filePath("config"));
        list.setRepeat(Playlist::RepeatAll);
        QSignalSpy notices(&session, &Session::notice);
        session.open(files);
        QTRY_VERIFY(!player.hasMedia());
        QCOMPARE(notices.size(), 2);
    }

    void thumbnails()
    {
        Thumbnailer thumbnails;
        QSignalSpy changed(&thumbnails, &Thumbnailer::imageChanged);
        thumbnails.request(m_media.filePath("episode 1.mkv"), 3);
        QVERIFY(changed.wait(5000));
        const QImage first = thumbnails.image();
        QVERIFY(!first.isNull());
        thumbnails.request(m_media.filePath("episode 1.mkv"), 15);
        QVERIFY(changed.wait(5000));
        QVERIFY(thumbnails.image() != first);
    }
};

QTEST_MAIN(CoreTests)
#include "core_tests.moc"
