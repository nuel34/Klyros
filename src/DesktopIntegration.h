#pragma once

#include "Session.h"

#include <QDBusAbstractAdaptor>
#include <QDBusObjectPath>

// Media keys and desktop players (MPRIS), and keeping the screen on while a
// video plays.
class DesktopIntegration : public QObject
{
    Q_OBJECT

public:
    DesktopIntegration(PlaybackController *playback, Playlist *playlist, Session *session, QObject *parent = nullptr);
    ~DesktopIntegration() override;

    PlaybackController *playback() const { return m_playback; }
    Playlist *playlist() const { return m_playlist; }
    Session *session() const { return m_session; }

signals:
    void raiseRequested();
    void quitRequested();

private:
    void updateInhibitor();

    PlaybackController *m_playback;
    Playlist *m_playlist;
    Session *m_session;
    bool m_wantsInhibit = false;
    bool m_waiting = false;
    uint m_cookie = 0;
};

class MprisRoot : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2")
    Q_PROPERTY(bool CanQuit READ yes CONSTANT)
    Q_PROPERTY(bool CanRaise READ yes CONSTANT)
    Q_PROPERTY(bool HasTrackList READ no CONSTANT)
    Q_PROPERTY(QString Identity READ identity CONSTANT)
    Q_PROPERTY(QString DesktopEntry READ desktopEntry CONSTANT)
    Q_PROPERTY(QStringList SupportedUriSchemes READ schemes CONSTANT)
    Q_PROPERTY(QStringList SupportedMimeTypes READ mimeTypes CONSTANT)

public:
    explicit MprisRoot(DesktopIntegration *desktop) : QDBusAbstractAdaptor(desktop), m_desktop(desktop) {}
    bool yes() const { return true; }
    bool no() const { return false; }
    QString identity() const { return QStringLiteral("Playfern"); }
    QString desktopEntry() const { return QStringLiteral("playfern"); }
    QStringList schemes() const { return {QStringLiteral("file"), QStringLiteral("http"), QStringLiteral("https")}; }
    QStringList mimeTypes() const { return {}; }

public slots:
    void Raise() { emit m_desktop->raiseRequested(); }
    void Quit() { emit m_desktop->quitRequested(); }

private:
    DesktopIntegration *m_desktop;
};

class MprisPlayer : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ status)
    Q_PROPERTY(double Rate READ rate WRITE setRate)
    Q_PROPERTY(double MinimumRate READ minimumRate CONSTANT)
    Q_PROPERTY(double MaximumRate READ maximumRate CONSTANT)
    Q_PROPERTY(QVariantMap Metadata READ metadata)
    Q_PROPERTY(double Volume READ volume WRITE setVolume)
    Q_PROPERTY(qlonglong Position READ position)
    Q_PROPERTY(bool CanGoNext READ yes CONSTANT)
    Q_PROPERTY(bool CanGoPrevious READ yes CONSTANT)
    Q_PROPERTY(bool CanPlay READ hasMedia)
    Q_PROPERTY(bool CanPause READ hasMedia)
    Q_PROPERTY(bool CanSeek READ hasMedia)
    Q_PROPERTY(bool CanControl READ yes CONSTANT)

public:
    explicit MprisPlayer(DesktopIntegration *desktop);
    QString status() const;
    double rate() const;
    void setRate(double rate);
    double minimumRate() const { return 0.25; }
    double maximumRate() const { return 4.0; }
    QVariantMap metadata() const;
    double volume() const;
    void setVolume(double volume);
    qlonglong position() const;
    bool yes() const { return true; }
    bool hasMedia() const { return m_desktop->playback()->hasMedia(); }

public slots:
    void Next() { m_desktop->session()->next(); }
    void Previous() { m_desktop->session()->previous(); }
    void Pause() { m_desktop->playback()->setPaused(true); }
    void PlayPause() { m_desktop->playback()->togglePause(); }
    void Stop() { m_desktop->playback()->stop(); }
    void Play() { m_desktop->playback()->setPaused(false); }
    void Seek(qlonglong offset) { m_desktop->playback()->seekRelative(offset / 1e6); }
    void SetPosition(const QDBusObjectPath &track, qlonglong position);
    void OpenUri(const QString &uri) { m_desktop->session()->openUrls({QUrl(uri)}); }

signals:
    void Seeked(qlonglong position);

private:
    void announce(const QStringList &properties);

    DesktopIntegration *m_desktop;
};
