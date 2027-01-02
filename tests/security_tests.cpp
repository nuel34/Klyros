#include "FilePicker.h"
#include "Session.h"
#include "TestMedia.h"
#include "Thumbnailer.h"

#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtQml/qqmlextensionplugin.h>
#include <QtTest>

Q_IMPORT_QML_PLUGIN(PlayfernPlugin)

// Stands in for yt-dlp while it exists, and notes how it was called.
class FakeYtDlp
{
    QTemporaryDir m_folder;
    QByteArray m_path = qgetenv("PATH");

public:
    explicit FakeYtDlp(const QString &script)
    {
        QFile file(m_folder.filePath("yt-dlp"));
        if (!file.open(QIODevice::WriteOnly))
            qFatal("could not write the stand-in for yt-dlp");
        file.write(("#!/bin/sh\necho \"$*\" >> '" + m_folder.filePath("calls") + "'\n" + script).toUtf8());
        file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        qputenv("PATH", m_folder.path().toUtf8() + ':' + m_path);
    }
    ~FakeYtDlp() { qputenv("PATH", m_path); }
    QString calls() const
    {
        QFile file(m_folder.filePath("calls"));
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    }
};

// Hostile files, names and servers. A server on this machine records every
// contact, so anything that reaches out without being asked to is caught.
class SecurityTests : public QObject
{
    Q_OBJECT

    QTemporaryDir m_folder;
    QTcpServer m_server;
    QStringList m_requests;
    QHash<QString, QByteArray> m_replies;

    QString canary(const QString &name) const
    {
        return QStringLiteral("http://127.0.0.1:%1/%2").arg(m_server.serverPort()).arg(name);
    }
    QString write(const QString &name, const QByteArray &content) const
    {
        QFile file(m_folder.filePath(name));
        return file.open(QIODevice::WriteOnly) && file.write(content) == content.size() ? file.fileName() : QString();
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QQuickStyle::setStyle("Basic");
        QVERIFY2(makeClip(m_folder.path(), "private.mkv"), "ffmpeg is needed to make the test clip");
        QCOMPARE(QProcess::execute("ffmpeg", {"-v", "error", "-y", "-i", m_folder.filePath("private.mkv"), "-map", "0:v",
            "-map", "0:a:0", "-c", "copy", m_folder.filePath("private.mkv.ts")}), 0);
        QVERIFY(m_server.listen(QHostAddress::LocalHost));
        connect(&m_server, &QTcpServer::newConnection, this, [this] {
            QTcpSocket *socket = m_server.nextPendingConnection();
            connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            connect(socket, &QTcpSocket::readyRead, this, [this, socket] {
                const QString path = QString::fromLatin1(socket->readLine()).section(u' ', 1, 1);
                socket->readAll();
                m_requests.append(path);
                socket->write(m_replies.value(path, "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"));
                socket->disconnectFromHost();
            });
        });
    }

    void init() { m_requests.clear(); }

    // A file that calls itself a video but is really a list of places to go.
    void disguisedFilesStayLocal_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("content");
        const QString web = QStringLiteral("%WEB%");
        const QString edlEntry = QStringLiteral("%%LEN%%%WEB%,length=5\n");
        for (const char *suffix : {"mkv", "mp4", "mp3"}) {
            const QString s = QString::fromLatin1(suffix);
            QTest::newRow(qPrintable("m3u as " + s)) << "m3u." + s << "#EXTM3U\n" + web + "\n";
            QTest::newRow(qPrintable("hls as " + s)) << "hls." + s
                << "#EXTM3U\n#EXT-X-VERSION:3\n#EXT-X-TARGETDURATION:5\n#EXTINF:5,\n" + web + "\n#EXT-X-ENDLIST\n";
            QTest::newRow(qPrintable("edl as " + s)) << "edl." + s << "# mpv EDL v0\n" + edlEntry;
            QTest::newRow(qPrintable("pls as " + s)) << "pls." + s << "[playlist]\nFile1=" + web + "\nNumberOfEntries=1\n";
            QTest::newRow(qPrintable("concat as " + s)) << "concat." + s << "ffconcat version 1.0\nfile '" + web + "'\n";
            QTest::newRow(qPrintable("cue as " + s)) << "cue." + s
                << "FILE \"" + web + "\" WAVE\n  TRACK 01 AUDIO\n    INDEX 01 00:00:00\n";
            QTest::newRow(qPrintable("dash as " + s)) << "dash." + s
                << "<?xml version=\"1.0\"?><MPD xmlns=\"urn:mpeg:dash:schema:mpd:2011\" type=\"static\" mediaPresentationDuration=\"PT5S\"><Period><AdaptationSet mimeType=\"video/mp4\"><Representation id=\"1\" bandwidth=\"1\"><BaseURL>" + web + "</BaseURL></Representation></AdaptationSet></Period></MPD>";
        }
        QTest::newRow("strm") << "x.strm" << web + "\n";
        QTest::newRow("sdp") << "x.sdp" << "v=0\no=- 0 0 IN IP4 127.0.0.1\ns=x\nc=IN IP4 127.0.0.1\nt=0 0\nm=video 5004 RTP/AVP 96\n";
    }
    void disguisedFilesStayLocal()
    {
        QFETCH(QString, name);
        QFETCH(QString, content);
        const QString web = canary("leak.mp4");
        content.replace("%LEN%", QString::number(web.size())).replace("%WEB%", web);
        const QString file = write(name, content.toUtf8());
        PlaybackController player("null");
        Playlist list;
        Session session(&player, &list, m_folder.filePath("config"));
        Thumbnailer thumbnails;
        thumbnails.request(file, 1);
        list.append({file});
        session.play(0);
        QTest::qWait(700);
        QVERIFY2(m_requests.isEmpty(), qPrintable("contacted the network: " + m_requests.join(' ')));
    }

    // The same, but pointing at another file on this computer.
    void disguisedFilesCannotOpenOthers_data()
    {
        QTest::addColumn<QString>("content");
        QTest::newRow("m3u") << "#EXTM3U\n%FILE%\n";
        QTest::newRow("edl") << "# mpv EDL v0\n%%LEN%%%FILE%,length=5\n";
        QTest::newRow("concat") << "ffconcat version 1.0\nfile '%FILE%'\n";
        QTest::newRow("cue") << "FILE \"%FILE%\" WAVE\n  TRACK 01 AUDIO\n    INDEX 01 00:00:00\n";
    }
    void disguisedFilesCannotOpenOthers()
    {
        QFETCH(QString, content);
        const QString target = m_folder.filePath("private.mkv");
        content.replace("%LEN%", QString::number(target.size())).replace("%FILE%", target);
        const QString file = write("trojan.mkv", content.toUtf8());
        PlaybackController player("null");
        player.load(file);
        QTest::qWait(900);
        QVERIFY2(!player.state()->value("audio_codec_name").isValid(), "played a file that was never opened");
    }

    // Subtitles beside a video are opened without being asked for.
    void subtitlesStayLocal_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("content");
        QTest::newRow("m3u") << "film.srt" << "#EXTM3U\n%WEB%\n";
        QTest::newRow("hls") << "film.vtt"
            << "#EXTM3U\n#EXT-X-VERSION:3\n#EXT-X-TARGETDURATION:5\n#EXTINF:5,\n%WEB%\n#EXT-X-ENDLIST\n";
        QTest::newRow("edl") << "film.ass" << "# mpv EDL v0\n%WEB%,length=5\n";
        QTest::newRow("image") << "film.srt" << "1\n00:00:00,000 --> 00:00:09,000\n<img src=\"%WEB%\">\n";
    }
    void subtitlesStayLocal()
    {
        QFETCH(QString, name);
        QFETCH(QString, content);
        QTemporaryDir folder;
        QVERIFY(QFile::copy(m_folder.filePath("private.mkv"), folder.filePath("film.mkv")));
        QFile subtitle(folder.filePath(name));
        QVERIFY(subtitle.open(QIODevice::WriteOnly));
        subtitle.write(content.replace("%WEB%", canary("sub.png")).toUtf8());
        subtitle.close();
        PlaybackController player("null");
        player.load(folder.filePath("film.mkv"));
        QTRY_VERIFY(player.position() > 0.2);
        player.addSubtitle(subtitle.fileName());
        QTest::qWait(500);
        QVERIFY2(m_requests.isEmpty(), qPrintable("contacted the network: " + m_requests.join(' ')));
    }

    // What a server answers must not lead back to local files.
    void serversCannotOpenLocalFiles_data()
    {
        QTest::addColumn<QByteArray>("type");
        QTest::addColumn<QString>("content");
        QTest::newRow("m3u") << QByteArray("audio/x-mpegurl") << "#EXTM3U\n%FILE%\n";
        QTest::newRow("m3u file url") << QByteArray("audio/x-mpegurl") << "#EXTM3U\nfile://%FILE%\n";
        QTest::newRow("edl") << QByteArray("text/plain") << "# mpv EDL v0\n%%LEN%%%FILE%,length=5\n";
        QTest::newRow("hls") << QByteArray("application/vnd.apple.mpegurl")
            << "#EXTM3U\n#EXT-X-VERSION:3\n#EXT-X-TARGETDURATION:20\n#EXTINF:20,\nfile://%FILE%\n#EXT-X-ENDLIST\n";
        QTest::newRow("hls local ts") << QByteArray("application/vnd.apple.mpegurl")
            << "#EXTM3U\n#EXT-X-VERSION:3\n#EXT-X-TARGETDURATION:20\n#EXTINF:20,\nfile://%FILE%.ts\n#EXT-X-ENDLIST\n";
        QTest::newRow("redirect") << QByteArray("redirect") << "file://%FILE%";
    }
    void serversCannotOpenLocalFiles()
    {
        QFETCH(QByteArray, type);
        QFETCH(QString, content);
        const QString target = m_folder.filePath("private.mkv");
        content.replace("%LEN%", QString::number(target.size())).replace("%FILE%", target);
        const QByteArray body = content.toUtf8();
        m_replies["/list"] = type == "redirect"
            ? "HTTP/1.1 302 Found\r\nLocation: " + body + "\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"
            : "HTTP/1.1 200 OK\r\nContent-Type: " + type + "\r\nContent-Length: " + QByteArray::number(body.size())
                + "\r\nConnection: close\r\n\r\n" + body;
        PlaybackController player("null");
        Playlist list;
        Session session(&player, &list, m_folder.filePath("config"));
        QVERIFY(session.openAddress(canary("list")));
        QTRY_VERIFY_WITH_TIMEOUT(!m_requests.isEmpty(), 8000);
        QTest::qWait(1500);
        QVERIFY2(!player.state()->value("audio_codec_name").isValid(), "a server made the player open a local file");
    }

    // A page's entries go through mpv's yt-dlp script, which before mpv 0.42 let
    // a line break add any address at all (CVE-2026-123095). The first line plays,
    // as the player gives up on a page whose first entry fails.
    void pagesCannotAddOtherAddresses_data()
    {
        QTest::addColumn<QString>("entry");
        QTest::addColumn<bool>("plays");
        QTest::newRow("local file") << canary("short.wav") + "\\n" + m_folder.filePath("private.mkv") << false;
        QTest::newRow("file address") << canary("short.wav") + "\\nfile://" + m_folder.filePath("private.mkv") << false;
        QTest::newRow("filter input") << canary("short.wav") + "\\nav://lavfi:sine=d=5" << false;
        QTest::newRow("ordinary entry") << canary("clip.mkv") << true;
    }
    void pagesCannotAddOtherAddresses()
    {
        QFETCH(QString, entry);
        QFETCH(bool, plays);
        QFile clip(m_folder.filePath("private.mkv"));
        QVERIFY(clip.open(QIODevice::ReadOnly));
        const auto answer = [](const QByteArray &type, const QByteArray &body) {
            return "HTTP/1.1 200 OK\r\nContent-Type: " + type + "\r\nContent-Length: " + QByteArray::number(body.size())
                + "\r\nConnection: close\r\n\r\n" + body;
        };
        m_replies["/page"] = answer("text/html", "<html><body>A page</body></html>");
        // A fifth of a second of silence: 8 kHz, one byte a sample.
        m_replies["/short.wav"] = answer("audio/wav", QByteArray::fromHex("524946466406000057415645666d7420100000000100010040"
            "1f0000401f00000100080064617461" "40060000") + QByteArray(1600, char(0x80)));
        m_replies["/clip.mkv"] = answer("video/x-matroska", clip.readAll());

        FakeYtDlp ytDlp("case \"$*\" in *--version*) echo 2026.12.12; exit ;; */page*) ;; *) exit 1 ;; esac\n"
                        "cat <<'END'\n{\"_type\": \"playlist\", \"title\": \"x\", \"extractor\": \"x\", \"webpage_url\": \""
                        + canary("page") + "\", \"entries\": [{\"title\": \"a\", \"url\": \"" + entry
                        + "\"}, {\"title\": \"b\", \"url\": \"" + canary("missing") + "\"}]}\nEND\n");
        PlaybackController player("null");
        Playlist list;
        Session session(&player, &list, m_folder.filePath("config"));
        // Polled: the map tells of changes made in QML only.
        const auto format = [&player] { return player.state()->value("file_format").toString(); };
        QVERIFY(session.openAddress(canary("page")));
        QTRY_VERIFY_WITH_TIMEOUT(ytDlp.calls().contains("/page"), 8000);
        if (plays) {
            QTRY_VERIFY_WITH_TIMEOUT(format().contains("mkv"), 8000);
        } else {
            QElapsedTimer timer;
            for (timer.start(); timer.elapsed() < 3000; QTest::qWait(10)) {
                QVERIFY2(format().isEmpty() || format() == "wav", qPrintable("a page made the player open " + format()));
            }
        }
    }

    // Only asked for its version, and never given the page. A direct stream needs
    // no yt-dlp and still plays.
    void unsafeYtDlpIsNotUsed_data()
    {
        QTest::addColumn<QString>("version");
        QTest::addColumn<QString>("notice");
        QTest::newRow("old") << "echo 2025.04.30" << "security holes";
        QTest::newRow("just too old") << "echo 2026.06.08" << "security holes";
        QTest::newRow("unknown") << "echo custom build" << "does not tell its version";
        QTest::newRow("silent") << "exit 1" << "does not tell its version";
        QTest::newRow("safe") << "echo 2026.06.09" << QString();
        QTest::newRow("safe nightly") << "echo 2026.06.09.232911" << QString();
    }
    void unsafeYtDlpIsNotUsed()
    {
        QFETCH(QString, version);
        QFETCH(QString, notice);
        QFile clip(m_folder.filePath("private.mkv"));
        QVERIFY(clip.open(QIODevice::ReadOnly));
        const QByteArray body = clip.readAll();
        m_replies["/clip.mkv"] = "HTTP/1.1 200 OK\r\nContent-Type: video/x-matroska\r\nContent-Length: "
            + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body;

        // The version comes late, so that a page could get ahead of it.
        FakeYtDlp ytDlp("case \"$*\" in *--version*) sleep 0.5; " + version + "; exit ;; esac\nexit 1\n");
        PlaybackController player("null");
        Playlist list;
        Session session(&player, &list, m_folder.filePath("config"));
        QStringList notices;
        connect(&session, &Session::notice, this, [&](const QString &text) { notices.append(text); });
        QVERIFY(session.openAddress(canary("nothing-here")));
        QTRY_VERIFY_WITH_TIMEOUT(notices.join(' ').contains("Cannot play"), 10000);
        if (notice.isEmpty()) {
            QVERIFY2(ytDlp.calls().contains("/nothing-here"), qPrintable(ytDlp.calls()));
            QVERIFY2(!notices.join(' ').contains("yt-dlp"), qPrintable(notices.join(' ')));
        } else {
            QCOMPARE(ytDlp.calls().trimmed(), QString("--ignore-config --version"));
            QVERIFY2(notices.join(' ').contains(notice), qPrintable(notices.join(' ')));
        }

        QVERIFY(session.openAddress(canary("clip.mkv")));
        QTRY_VERIFY_WITH_TIMEOUT(player.state()->value("file_format").toString().contains("mkv"), 10000);
        QCOMPARE(ytDlp.calls().count("--version"), 1);
    }

    // mpv would go on to other programs when yt-dlp is not there.
    void otherDownloadersAreNotUsed()
    {
        QTemporaryDir bin;
        const QByteArray path = qgetenv("PATH");
        QFile other(bin.filePath("youtube-dl"));
        QVERIFY(other.open(QIODevice::WriteOnly));
        other.write(("#!/bin/sh\necho x > '" + bin.filePath("called") + "'\n").toUtf8());
        other.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        other.close();
        qputenv("PATH", bin.path().toUtf8());
        PlaybackController player("null");
        Playlist list;
        Session session(&player, &list, m_folder.filePath("config"));
        QStringList notices;
        connect(&session, &Session::notice, this, [&](const QString &text) { notices.append(text); });
        session.openAddress(canary("nothing-here"));
        const bool failed = QTest::qWaitFor([&] { return notices.join(' ').contains("Cannot play"); }, 10000);
        qputenv("PATH", path);
        QVERIFY(failed);
        QVERIFY(!QFile::exists(bin.filePath("called")));
    }

    // Also while the player runs, and when an earlier version left them open.
    void settingsArePrivateFromTheStart()
    {
        const QString file = m_folder.filePath("config-start/settings.ini");
        const auto isPrivate = [&file] {
            return QFile::exists(file)
                && !(QFile::permissions(file) & (QFile::ReadGroup | QFile::ReadOther | QFile::WriteGroup | QFile::WriteOther));
        };
        for (int run = 0; run < 2; ++run) {
            PlaybackController player("null");
            Playlist list;
            Session session(&player, &list, QFileInfo(file).path());
            QVERIFY(isPrivate());
            session.saveSetting("test", run);
            QTRY_VERIFY(QSettings(file, QSettings::IniFormat).value("interface/test").toInt() == run);
            QTest::qWait(300);
            QVERIFY(isPrivate());
            QVERIFY(QFile::setPermissions(file, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther));
        }
    }

    // Names inside a file are shown in menus and must stay plain text.
    void textFromFilesIsNotMarkup()
    {
        const QString image = "<img src=\"" + canary("pixel.png") + "\">";
        QFile chapters(m_folder.filePath("evil.ffmeta"));
        QVERIFY(chapters.open(QIODevice::WriteOnly));
        chapters.write((";FFMETADATA1\ntitle=" + image + "\n[CHAPTER]\nTIMEBASE=1/1\nSTART=0\nEND=10\ntitle="
                        + QString(image).replace("=", "\\=") + "\n").toUtf8());
        chapters.close();
        QProcess ffmpeg;
        ffmpeg.start("ffmpeg", {"-v", "error", "-y", "-i", m_folder.filePath("private.mkv"), "-f", "ffmetadata",
            "-i", chapters.fileName(), "-map", "0", "-map_metadata", "1", "-map_chapters", "1", "-c", "copy",
            "-metadata:s:a:0", "title=" + image, "-metadata:s:s:0", "title=" + image, m_folder.filePath("evil.mkv")});
        QVERIFY(ffmpeg.waitForFinished(20000) && ffmpeg.exitCode() == 0);
        const QString named = m_folder.filePath("<img src=\"" + QString("x") + "\"><b>bold<b>.mkv");
        QVERIFY(QFile::copy(m_folder.filePath("evil.mkv"), named));

        PlaybackController player("null");
        Playlist list;
        Session session(&player, &list, m_folder.filePath("config-ui"));
        FilePicker picker;
        Thumbnailer thumbnails;
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperties({
            {"playback", QVariant::fromValue(&player)}, {"playlist", QVariant::fromValue(&list)},
            {"session", QVariant::fromValue(&session)}, {"picker", QVariant::fromValue(&picker)},
            {"thumbnails", QVariant::fromValue(&thumbnails)}});
        engine.loadFromModule("Playfern", "Main");
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
        QVERIFY(window && QTest::qWaitForWindowExposed(window));
        session.open({m_folder.filePath("evil.mkv"), named});
        QTRY_VERIFY(!player.state()->value("chapter_list").toList().isEmpty());
        QTRY_VERIFY(player.hasVideo());
        for (const char *panel : {"playlistOpen", "infoOpen"})
            window->setProperty(panel, true);
        QMetaObject::invokeMethod(window, "say", Q_ARG(QVariant, image));
        player.setPaused(true);

        // Open every menu, so everything that can be drawn is drawn.
        auto *menu = window->findChild<QObject *>("contextMenu");
        QVERIFY(QMetaObject::invokeMethod(menu, "open"));
        int opened = 0;
        for (QObject *child : engine.rootObjects().first()->findChildren<QObject *>()) {
            if (child->inherits("QQuickMenu") && child != menu) {
                QMetaObject::invokeMethod(child, "open");
                ++opened;
                QTest::qWait(40);
            }
        }
        QVERIFY2(opened > 5, qPrintable(QString::number(opened)));
        QTest::qWait(600);
        QVERIFY2(m_requests.isEmpty(), qPrintable("a title loaded " + m_requests.join(' ')));

        // Even without a request, no text may be read as markup.
        int texts = 0;
        const std::function<void(QQuickItem *)> check = [&](QQuickItem *item) {
            if (item->inherits("QQuickText") && item->property("text").toString().contains("<img")) {
                ++texts;
                QCOMPARE(item->property("textFormat").toInt(), int(Qt::PlainText));
            }
            for (QQuickItem *child : item->childItems())
                check(child);
        };
        check(window->contentItem()->parentItem() ? window->contentItem()->parentItem() : window->contentItem());
        QVERIFY2(texts > 3, qPrintable(QString::number(texts)));
    }

    // Saving a playlist must not turn an odd file name into another entry.
    void savedPlaylistsKeepOneEntryPerFile()
    {
        const QString odd = write("a\nhttp:\\\\evil.mkv", "x");
        QVERIFY(!odd.isEmpty());
        const QString injected = m_folder.filePath("a.mkv\n" + canary("injected.mp4"));
        const QString saved = m_folder.filePath("saved.m3u8");
        QVERIFY(Playlist::writeM3u(saved, {m_folder.filePath("private.mkv"), injected}));
        QCOMPARE(Playlist::readM3u(saved), QStringList{m_folder.filePath("private.mkv")});
    }

    void privateDataIsNotStored()
    {
        const QString config = m_folder.filePath("config-private");
        {
            PlaybackController player("null");
            Playlist list;
            Session session(&player, &list, config);
            session.openAddress(canary("video.mp4?token=hunter2").replace("http://", "http://user:hunter3@"));
            QTest::qWait(1500);
            QVERIFY(!session.title().contains("hunter"));
            session.toggleBookmark();
        }
        QDirIterator files(config, QDir::Files);
        while (files.hasNext()) {
            QFile file(files.next());
            QVERIFY(file.open(QIODevice::ReadOnly));
            QVERIFY2(!file.readAll().contains("hunter"), qPrintable(file.fileName()));
            QVERIFY2(!(file.permissions() & (QFile::ReadGroup | QFile::ReadOther)), qPrintable(file.fileName()));
        }
    }

    // Special files would block the player or read a device.
    void specialFilesAreRefused()
    {
        QCOMPARE(QProcess::execute("mkfifo", {m_folder.filePath("pipe.mkv"), m_folder.filePath("pipe.m3u")}), 0);
        QVERIFY(!Playlist::folderMedia(m_folder.path()).join(' ').contains("pipe"));
        PlaybackController player("null");
        Playlist list;
        Session session(&player, &list, m_folder.filePath("config"));
        session.open({m_folder.filePath("pipe.mkv"), m_folder.filePath("pipe.m3u"), "/dev/zero", "/dev/video0"});
        QCOMPARE(list.count(), 0);
        QVERIFY(Playlist::readM3u(m_folder.filePath("pipe.m3u")).isEmpty());
    }

    void hugePlaylistStaysResponsive()
    {
        QByteArray content;
        for (int i = 0; i < 300000; ++i)
            content += "private.mkv\n";
        const QString file = write("huge.m3u", content);
        QElapsedTimer timer;
        timer.start();
        const QStringList media = Playlist::readM3u(file);
        qInfo() << media.size() << "entries read in" << timer.elapsed() << "ms";
        QVERIFY(timer.elapsed() < 3000);
        QVERIFY(media.size() <= 20000);
    }
};

QTEST_MAIN(SecurityTests)
#include "security_tests.moc"
