#include "DesktopIntegration.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

namespace {

const QString mprisPath = QStringLiteral("/org/mpris/MediaPlayer2");
const QString trackPath = QStringLiteral("/org/playfern/track");

QDBusMessage screenSaverCall(const QString &method)
{
    return QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.ScreenSaver"),
                                          QStringLiteral("/org/freedesktop/ScreenSaver"),
                                          QStringLiteral("org.freedesktop.ScreenSaver"), method);
}

} // namespace

DesktopIntegration::DesktopIntegration(PlaybackController *playback, Playlist *playlist, Session *session,
                                       QObject *parent)
    : QObject(parent)
    , m_playback(playback)
    , m_playlist(playlist)
    , m_session(session)
{
    new MprisRoot(this);
    new MprisPlayer(this);
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return;
    bus.registerObject(mprisPath, this);
    const QString name = QStringLiteral("org.mpris.MediaPlayer2.playfern");
    if (!bus.registerService(name)) // A second window needs a name of its own.
        bus.registerService(name + QStringLiteral(".instance%1").arg(QCoreApplication::applicationPid()));

    connect(playback, &PlaybackController::stateChanged, this, &DesktopIntegration::updateInhibitor);
}

DesktopIntegration::~DesktopIntegration()
{
    if (m_cookie) {
        QDBusMessage call = screenSaverCall(QStringLiteral("UnInhibit"));
        QDBusConnection::sessionBus().send(call << m_cookie);
    }
}

void DesktopIntegration::updateInhibitor()
{
    m_wantsInhibit = m_playback->playing() && m_playback->hasVideo();
    if (m_waiting || m_wantsInhibit == (m_cookie != 0))
        return;
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!m_wantsInhibit) {
        QDBusMessage call = screenSaverCall(QStringLiteral("UnInhibit"));
        bus.send(call << m_cookie);
        m_cookie = 0;
        return;
    }
    QDBusMessage call = screenSaverCall(QStringLiteral("Inhibit"));
    call << QStringLiteral("Playfern") << tr("Playing a video");
    m_waiting = true;
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *done) {
        const QDBusPendingReply<uint> reply = *done;
        done->deleteLater();
        m_waiting = false;
        if (reply.isError())
            return; // No such service here; asked again at the next change.
        m_cookie = reply.value();
        updateInhibitor(); // Playback may have stopped while this was on its way.
    });
}

MprisPlayer::MprisPlayer(DesktopIntegration *desktop)
    : QDBusAbstractAdaptor(desktop)
    , m_desktop(desktop)
{
    connect(desktop->playback(), &PlaybackController::stateChanged, this, [this] {
        announce({QStringLiteral("PlaybackStatus"), QStringLiteral("CanPlay"), QStringLiteral("CanPause"),
                  QStringLiteral("CanSeek")});
    });
    connect(desktop->playback(), &PlaybackController::durationChanged, this,
            [this] { announce({QStringLiteral("Metadata")}); });
    connect(desktop->session(), &Session::titleChanged, this, [this] { announce({QStringLiteral("Metadata")}); });
    connect(desktop->playback()->state(), &QQmlPropertyMap::valueChanged, this, [this](const QString &name) {
        if (name == u"volume")
            announce({QStringLiteral("Volume")});
        else if (name == u"speed")
            announce({QStringLiteral("Rate")});
    });
}

QString MprisPlayer::status() const
{
    if (!hasMedia())
        return QStringLiteral("Stopped");
    return m_desktop->playback()->playing() ? QStringLiteral("Playing") : QStringLiteral("Paused");
}

double MprisPlayer::rate() const
{
    const double speed = m_desktop->playback()->state()->value(QStringLiteral("speed")).toDouble();
    return speed > 0 ? speed : 1.0;
}

void MprisPlayer::setRate(double rate)
{
    if (rate > 0)
        m_desktop->playback()->set(QStringLiteral("speed"), qBound(minimumRate(), rate, maximumRate()));
}

QVariantMap MprisPlayer::metadata() const
{
    if (!hasMedia())
        return {{"mpris:trackid", QVariant::fromValue(QDBusObjectPath("/org/mpris/MediaPlayer2/TrackList/NoTrack"))}};
    return {{"mpris:trackid", QVariant::fromValue(QDBusObjectPath(trackPath))},
            {"mpris:length", static_cast<qlonglong>(m_desktop->playback()->duration() * 1e6)},
            {"xesam:title", m_desktop->session()->title()}};
}

double MprisPlayer::volume() const
{
    return m_desktop->playback()->state()->value(QStringLiteral("volume")).toDouble() / 100.0;
}

void MprisPlayer::setVolume(double volume)
{
    m_desktop->playback()->set(QStringLiteral("volume"), qBound(0.0, volume * 100.0, 100.0));
}

qlonglong MprisPlayer::position() const
{
    return static_cast<qlonglong>(m_desktop->playback()->position() * 1e6);
}

void MprisPlayer::SetPosition(const QDBusObjectPath &track, qlonglong position)
{
    if (track.path() == trackPath && position >= 0 && position <= m_desktop->playback()->duration() * 1e6)
        m_desktop->playback()->seek(position / 1e6);
}

void MprisPlayer::announce(const QStringList &properties)
{
    QVariantMap changed;
    for (const QString &property : properties)
        changed.insert(property, this->property(property.toLatin1().constData()));
    QDBusMessage signal = QDBusMessage::createSignal(mprisPath, QStringLiteral("org.freedesktop.DBus.Properties"),
                                                     QStringLiteral("PropertiesChanged"));
    signal << QStringLiteral("org.mpris.MediaPlayer2.Player") << changed << QStringList();
    QDBusConnection::sessionBus().send(signal);
}
