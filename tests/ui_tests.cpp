#include "FilePicker.h"
#include "Session.h"
#include "TestMedia.h"
#include "Thumbnailer.h"

#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QtQml/qqmlextensionplugin.h>
#include <QtTest>

Q_IMPORT_QML_PLUGIN(PlayfernPlugin)

// Drives the real window with keys and clicks. Any QML warning is a failure.
class UiTests : public QObject
{
    Q_OBJECT

    QTemporaryDir m_folder;
    PlaybackController *m_player = nullptr;
    Playlist *m_playlist = nullptr;
    Session *m_session = nullptr;
    FilePicker *m_picker = nullptr;
    Thumbnailer *m_thumbnails = nullptr;
    QQmlApplicationEngine *m_engine = nullptr;
    QQuickWindow *m_window = nullptr;

    QVariant state(const char *name) const { return m_player->state()->value(QString::fromLatin1(name)); }
    QString osd() const { return m_window->findChild<QQuickItem *>("osd")->property("text").toString(); }
    void press(Qt::Key key, Qt::KeyboardModifiers modifiers = {}) { QTest::keyClick(m_window, key, modifiers); }
    // Set PLAYFERN_SHOTS to a folder to look at the window in each state.
    void shot(const QString &name)
    {
        const QString folder = qEnvironmentVariable("PLAYFERN_SHOTS");
        if (folder.isEmpty())
            return;
        QTest::qWait(150);
        m_window->grabWindow().save(folder + "/" + name + ".png");
    }
    static QPoint centre(const QQuickItem *item) { return item->mapToScene({item->width() / 2, item->height() / 2}).toPoint(); }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QTest::failOnWarning();
        QQuickStyle::setStyle("Basic");
        QVERIFY2(makeClip(m_folder.path(), "clip 1.mkv"), "ffmpeg is needed to make the test clip");
        QVERIFY(QFile::copy(m_folder.filePath("clip 1.mkv"), m_folder.filePath("clip 2.mkv")));

        m_player = new PlaybackController("null");
        m_playlist = new Playlist;
        m_session = new Session(m_player, m_playlist, m_folder.filePath("config"));
        m_picker = new FilePicker;
        m_thumbnails = new Thumbnailer;
        m_engine = new QQmlApplicationEngine;
        m_engine->rootContext()->setContextProperties({
            {"playback", QVariant::fromValue(m_player)}, {"playlist", QVariant::fromValue(m_playlist)},
            {"session", QVariant::fromValue(m_session)}, {"picker", QVariant::fromValue(m_picker)},
            {"thumbnails", QVariant::fromValue(m_thumbnails)}});
        m_engine->loadFromModule("Playfern", "Main");
        QVERIFY(!m_engine->rootObjects().isEmpty());
        m_window = qobject_cast<QQuickWindow *>(m_engine->rootObjects().constFirst());
        QVERIFY(QTest::qWaitForWindowExposed(m_window));
        m_window->requestActivate();
        QTRY_VERIFY(m_window->isActive());

        auto *logo = m_window->findChild<QQuickItem *>("startLogo");
        QVERIFY(logo && logo->isVisible());
        QTRY_COMPARE(logo->property("status").toInt(), 1); // Image.Ready
        shot("start");
        m_session->open({m_folder.filePath("clip 1.mkv")});
        QTRY_VERIFY(m_player->position() > 0.1);
        QVERIFY(!logo->isVisible());
        m_player->setPaused(true);
        QTRY_VERIFY(!m_player->playing());
    }

    void cleanupTestCase()
    {
        delete m_engine;
        delete m_thumbnails;
        delete m_picker;
        delete m_session;
        delete m_playlist;
        delete m_player;
    }

    void keys()
    {
        press(Qt::Key_Space);
        QTRY_VERIFY(m_player->playing());
        press(Qt::Key_Space);
        QTRY_VERIFY(!m_player->playing());

        const int volume = state("volume").toInt();
        press(Qt::Key_Up);
        press(Qt::Key_Up);
        QTRY_COMPARE(state("volume").toInt(), volume + 10);
        QCOMPARE(osd(), QString("Volume %1%").arg(volume + 10));

        press(Qt::Key_C);
        QTRY_COMPARE(state("speed").toDouble(), 1.1);
        press(Qt::Key_Z);
        QTRY_COMPARE(state("speed").toDouble(), 1.0);

        press(Qt::Key_E);
        QTRY_COMPARE(state("brightness").toInt(), 2);
        press(Qt::Key_Q);
        QTRY_COMPARE(state("brightness").toInt(), 0);

        const double before = m_player->position();
        press(Qt::Key_Right);
        QTRY_VERIFY(qAbs(m_player->position() - before - 5) < 0.3);
        press(Qt::Key_A);
        QTRY_VERIFY(state("track_list").toList().at(2).toMap().value("selected").toBool());
        press(Qt::Key_PageDown);
        QTRY_COMPARE(m_playlist->current(), 1);
        press(Qt::Key_PageUp);
        QTRY_COMPARE(m_playlist->current(), 0);
    }

    void panels()
    {
        for (const auto &[key, property] : {std::pair{Qt::Key_F6, "playlistOpen"}, {Qt::Key_F7, "controlsOpen"}, {Qt::Key_Tab, "infoOpen"}}) {
            QCOMPARE(m_window->property(property).toBool(), false);
            press(key);
            QTRY_VERIFY(m_window->property(property).toBool());
            shot(property);
            press(key);
            QTRY_VERIFY(!m_window->property(property).toBool());
        }
        for (int tab = 0; tab < 4; ++tab) {
            QVERIFY(QMetaObject::invokeMethod(m_window, "showControls", Q_ARG(QVariant, tab)));
            shot(QString("tab%1").arg(tab));
        }
        press(Qt::Key_F7);
    }

    void fullscreen()
    {
        press(Qt::Key_Return);
        QTRY_COMPARE(m_window->visibility(), QWindow::FullScreen);
        press(Qt::Key_Escape);
        QTRY_VERIFY(m_window->visibility() != QWindow::FullScreen);
    }

    void clickingTheVideoPauses()
    {
        auto *area = m_window->findChild<QQuickItem *>("videoArea");
        const bool playing = m_player->playing();
        QTest::mouseClick(m_window, Qt::LeftButton, {}, centre(area));
        QTRY_COMPARE(m_player->playing(), !playing);
        m_player->setPaused(true);
        QTRY_VERIFY(!m_player->playing());
    }

    void seekBar()
    {
        auto *area = m_window->findChild<QQuickItem *>("seekArea");
        QTRY_VERIFY(m_player->duration() > 19);
        QTest::mouseClick(m_window, Qt::LeftButton, {}, centre(area));
        QTRY_VERIFY(qAbs(m_player->position() - m_player->duration() / 2) < 0.3);
        QTest::mouseMove(m_window, centre(area) + QPoint(80, 0));
        QTRY_VERIFY(!m_thumbnails->image().isNull());
        // The clip is a colourful pattern, so a visible preview has strong colours.
        const auto *picture = m_window->findChild<QQuickItem *>("thumbnail");
        QTRY_VERIFY(m_window->grabWindow().pixelColor(centre(picture)).saturation() > 80);
        shot("seek");
    }

    void contextMenu()
    {
        auto *area = m_window->findChild<QQuickItem *>("videoArea");
        auto *menu = m_window->findChild<QObject *>("contextMenu");
        QTest::mouseClick(m_window, Qt::RightButton, {}, centre(area));
        QTRY_VERIFY(menu->property("opened").toBool());
        // Down into the submenus, which are only built once opened.
        for (int i = 0; i < 6; ++i)
            press(Qt::Key_Down);
        press(Qt::Key_Right);
        shot("menu");
        press(Qt::Key_Escape);
        press(Qt::Key_Escape);
        QTRY_VERIFY(!menu->property("visible").toBool());
    }

    void goToTimeDoesNotTriggerShortcuts()
    {
        const int volume = state("volume").toInt();
        press(Qt::Key_G);
        QTRY_VERIFY(m_window->activeFocusItem() && m_window->activeFocusItem()->objectName() == "promptField");
        shot("prompt");
        for (const char key : {'0', ':', '0', '3'})
            QTest::keyClick(m_window, key);
        press(Qt::Key_Return);
        QTRY_VERIFY(qAbs(m_player->position() - 3) < 0.2);
        QCOMPARE(state("volume").toInt(), volume);
        QTRY_VERIFY(!m_window->property("popupOpen").toBool());
        QVERIFY(m_window->visibility() != QWindow::FullScreen);
    }

    void bookmarksAndHelp()
    {
        press(Qt::Key_P);
        QTRY_COMPARE(m_session->bookmarks().size(), 1);
        press(Qt::Key_F1);
        auto *help = m_window->findChild<QObject *>("shortcutHelp");
        QTRY_VERIFY(help->property("opened").toBool());
        shot("help");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!m_window->property("helpOpen").toBool());
    }
};

QTEST_MAIN(UiTests)
#include "ui_tests.moc"
