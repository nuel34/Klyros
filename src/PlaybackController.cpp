#include "PlaybackController.h"

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>

#include <clocale>
#include <cmath>
#include <vector>

#include <mpv/client.h>

namespace {

constexpr quint64 screenshotReply = 1;
constexpr quint64 firstGeneration = 1000; // Above the fixed reply numbers.
constexpr int bandFrequencies[] = {31, 62, 125, 250, 500, 1000, 2000, 4000, 8000, 16000};

const char *const observedProperties[] = {
    "pause", "time-pos", "duration", "eof-reached", "idle-active", "seekable",
    "paused-for-cache", "cache-buffering-state", "media-title",
    "volume", "mute", "speed", "audio-delay", "audio-device", "audio-device-list",
    "brightness", "contrast", "saturation", "gamma", "hue",
    "video-aspect-override", "video-rotate", "video-zoom", "panscan", "deinterlace",
    "hwdec", "hwdec-current", "video-params", "video-codec", "video-bitrate",
    "container-fps", "frame-drop-count",
    "audio-codec-name", "audio-params", "audio-bitrate",
    "sub-delay", "sub-scale", "sub-pos", "sub-visibility",
    "track-list", "chapter-list", "chapter", "ab-loop-a", "ab-loop-b", "file-format",
};

QVariant fromNode(const mpv_node &node)
{
    switch (node.format) {
    case MPV_FORMAT_STRING:
        return QString::fromUtf8(node.u.string);
    case MPV_FORMAT_FLAG:
        return node.u.flag != 0;
    case MPV_FORMAT_INT64:
        return static_cast<double>(node.u.int64);
    case MPV_FORMAT_DOUBLE:
        return node.u.double_;
    case MPV_FORMAT_NODE_ARRAY: {
        QVariantList list;
        for (int i = 0; i < node.u.list->num; ++i)
            list.append(fromNode(node.u.list->values[i]));
        return list;
    }
    case MPV_FORMAT_NODE_MAP: {
        QVariantMap map;
        for (int i = 0; i < node.u.list->num; ++i)
            map.insert(QString::fromUtf8(node.u.list->keys[i]), fromNode(node.u.list->values[i]));
        return map;
    }
    default:
        return {};
    }
}

QString stateKey(const char *property)
{
    return QString::fromLatin1(property).replace(u'-', u'_');
}

} // namespace

PlaybackController::PlaybackController(const QString &audioOutput, QObject *parent)
    : QObject(parent)
#if QT_VERSION >= QT_VERSION_CHECK(6, 11, 0)
    , m_state(QQmlPropertyMap::create(this))
#else
    , m_state(new QQmlPropertyMap(this))
#endif
{
    for (const char *property : observedProperties)
        m_state->insert(stateKey(property), QVariant());
    for (int i = 0; i < equalizerBands; ++i)
        m_equalizer.append(0.0);

    // mpv refuses to start unless numbers use '.', and Qt has just applied the
    // user's locale, which may write them with ','.
    std::setlocale(LC_NUMERIC, "C");

    m_mpv = mpv_create();
    if (!m_mpv)
        return;

    const QByteArray ao = audioOutput.toUtf8();
    m_ytDlpPath = QStandardPaths::findExecutable(QStringLiteral("yt-dlp"));
    const struct Option {
        const char *name;
        const char *value;
    } options[] = {
        {"config", "no"},
        {"load-scripts", "no"},
        {"terminal", "no"},
        {"msg-level", "all=warn"},
        {"audio-display", "embedded-first"},
        {"vo", "libmpv"},
        {"ao", ao.constData()},
        {"keep-open", "yes"},
        {"idle", "yes"},
        {"hwdec", "auto-safe"},
        {"volume-max", "150"},
        {"sub-auto", "fuzzy"},
        {"subs-fallback", "yes"}, // Show subtitles even when the file does not mark them as default.
        {"audio-file-auto", "no"},
        {"osd-level", "0"},
        {"input-default-bindings", "no"},
        {"input-vo-keyboard", "no"},
        // Web pages are resolved with yt-dlp, only for addresses the user opens,
        // and not before checkYtDlp() has found it safe.
        {"ytdl", m_ytDlpPath.isEmpty() ? "no" : "yes"},
        // A stream's own parts may only come from the web, never from this computer.
        {"demuxer-lavf-o", "protocol_whitelist=[http,https,tcp,tls,crypto,data,httpproxy]"},
        // Subtitles beside a file are opened by themselves, so nothing may refer
        // elsewhere unless load() allows it.
        {"access-references", "no"},
        {"load-unsafe-playlists", "no"},
        {"tls-verify", "yes"},
    };
    for (const Option &option : options) {
        if (mpv_set_option_string(m_mpv, option.name, option.value) < 0) {
            qWarning("libmpv rejected the required option '%s'", option.name);
            mpv_destroy(m_mpv);
            m_mpv = nullptr;
            return;
        }
    }
    // Only the program that is checked: mpv would also try others, as youtube-dl.
    if (!m_ytDlpPath.isEmpty()) {
        QByteArray name("ytdl_hook-ytdl_path");
        QByteArray path = QFile::encodeName(m_ytDlpPath);
        char *names[] = {name.data()};
        mpv_node value{};
        value.format = MPV_FORMAT_STRING;
        value.u.string = path.data();
        mpv_node_list list{1, &value, names};
        mpv_node map{};
        map.format = MPV_FORMAT_NODE_MAP;
        map.u.list = &list;
        if (mpv_set_option(m_mpv, "script-opts", MPV_FORMAT_NODE, &map) < 0) {
            qWarning("libmpv rejected the path of yt-dlp");
            mpv_destroy(m_mpv);
            m_mpv = nullptr;
            return;
        }
    }
    // mpv's own overlays and menus are never shown here. Older versions lack
    // some of these names, which is fine.
    for (const char *script : {"load-stats-overlay", "load-console", "load-osd-console", "load-select",
                               "load-positioning", "load-commands", "load-context-menu", "load-auto-profiles"})
        mpv_set_option_string(m_mpv, script, "no");
    if (mpv_initialize(m_mpv) < 0) {
        mpv_destroy(m_mpv);
        m_mpv = nullptr;
        return;
    }

    // Ahead of mpv's own yt-dlp script, which waits at 10.
    mpv_hook_add(m_mpv, 0, "on_load", 0);

    for (const char *property : observedProperties) {
        // Listing the devices opens PipeWire, which can hang mpv where it is not
        // running, as in a container. The tests' silent output has none to list.
        if (audioOutput == u"null" && qstrcmp(property, "audio-device-list") == 0)
            continue;
        mpv_observe_property(m_mpv, 0, property, MPV_FORMAT_NODE);
    }

    // Called on an mpv thread, which must not call back into mpv.
    mpv_set_wakeup_callback(m_mpv, [](void *self) {
        QMetaObject::invokeMethod(static_cast<PlaybackController *>(self),
                                  &PlaybackController::processEvents, Qt::QueuedConnection);
    }, this);
}

PlaybackController::~PlaybackController()
{
    if (m_mpv) {
        mpv_set_wakeup_callback(m_mpv, nullptr, nullptr);
        mpv_terminate_destroy(m_mpv);
    }
}

bool PlaybackController::playing() const
{
    return hasMedia() && !m_state->value(QStringLiteral("pause")).toBool()
        && !m_state->value(QStringLiteral("eof_reached")).toBool();
}

void PlaybackController::processEvents()
{
    while (m_mpv) {
        const mpv_event *event = mpv_wait_event(m_mpv, 0);
        switch (event->event_id) {
        case MPV_EVENT_NONE:
            return;
        case MPV_EVENT_PROPERTY_CHANGE: {
            const auto *change = static_cast<mpv_event_property *>(event->data);
            const QVariant value = change->format == MPV_FORMAT_NODE
                ? fromNode(*static_cast<mpv_node *>(change->data)) : QVariant();
            handleProperty(stateKey(change->name), value);
            break;
        }
        case MPV_EVENT_GET_PROPERTY_REPLY: {
            // An answer about a file that has been replaced since is dropped.
            if (event->reply_userdata != firstGeneration + m_generation)
                break;
            const auto *reply = static_cast<mpv_event_property *>(event->data);
            const QVariant value = event->error >= 0 && reply->format == MPV_FORMAT_NODE
                ? fromNode(*static_cast<mpv_node *>(reply->data)) : QVariant();
            const QString name = stateKey(reply->name);
            if (name == u"time_pos") {
                m_opening = false;
                handleProperty(name, value);
            } else {
                m_duration = value.toDouble();
                emit durationChanged();
            }
            break;
        }
        case MPV_EVENT_FILE_LOADED:
            // Asked for in this order, so the position's answer ends the opening.
            for (const char *property : {"duration", "time-pos"})
                mpv_get_property_async(m_mpv, firstGeneration + m_generation, property, MPV_FORMAT_NODE);
            emit mediaLoaded();
            break;
        case MPV_EVENT_END_FILE: {
            const auto *end = static_cast<mpv_event_end_file *>(event->data);
            if (end->reason == MPV_END_FILE_REASON_ERROR && hasMedia())
                emit loadFailed(QString::fromUtf8(mpv_error_string(end->error)));
            break;
        }
        case MPV_EVENT_HOOK:
            checkAddress(static_cast<mpv_event_hook *>(event->data)->id);
            break;
        case MPV_EVENT_COMMAND_REPLY:
            if (event->reply_userdata == screenshotReply) {
                if (event->error < 0)
                    emit errorOccurred(tr("Could not save the screenshot"));
                else
                    emit screenshotSaved(m_screenshotPath);
            } else if (event->error < 0) {
                qWarning("mpv command failed: %s", mpv_error_string(event->error));
            }
            break;
        default:
            break;
        }
    }
}

void PlaybackController::handleProperty(const QString &name, const QVariant &newValue)
{
    // mpv reports this one as a list of decoders to try, but it is set as text.
    const QVariant value = name == u"hwdec" ? newValue.toStringList().join(u',') : newValue;
    m_state->insert(name, value);

    if (name == u"time_pos") {
        if (m_opening || !hasMedia() || !value.isValid())
            return;
        m_position = value.toDouble();
        emit positionChanged();
    } else if (name == u"duration") {
        if (m_opening || !hasMedia())
            return;
        m_duration = value.toDouble();
        emit durationChanged();
    } else if (name == u"track_list") {
        m_hasVideo = false;
        for (const QVariant &track : value.toList()) {
            const QVariantMap map = track.toMap();
            if (map.value(QStringLiteral("type")).toString() == u"video" && !map.value(QStringLiteral("albumart")).toBool())
                m_hasVideo = true;
        }
        emit stateChanged();
    } else if (name == u"pause" || name == u"eof_reached") {
        emit stateChanged();
        if (name == u"eof_reached" && value.toBool())
            emit endReached();
    }
}

void PlaybackController::command(const QStringList &arguments, quint64 id)
{
    if (!m_mpv)
        return;
    QList<QByteArray> bytes;
    for (const QString &argument : arguments)
        bytes.append(argument.toUtf8());
    std::vector<const char *> pointers;
    for (const QByteArray &argument : std::as_const(bytes))
        pointers.push_back(argument.constData());
    pointers.push_back(nullptr);
    mpv_command_async(m_mpv, id, pointers.data());
}

void PlaybackController::set(const QString &property, const QVariant &value)
{
    if (!m_mpv)
        return;
    QByteArray text = value.toString().toUtf8();
    if (value.typeId() == QMetaType::Bool)
        text = value.toBool() ? "yes" : "no";
    const char *data = text.constData();
    mpv_set_property_async(m_mpv, 0, property.toLatin1().constData(), MPV_FORMAT_STRING, &data);

    // mpv reports nothing if this undoes an adjust() it has not reported yet,
    // so the value shown early has to be replaced here.
    const QString key = stateKey(property.toLatin1().constData());
    if (m_adjusted.contains(key))
        m_state->insert(key, value);
}

void PlaybackController::adjust(const QString &property, double delta, double minimum, double maximum)
{
    const double current = m_state->value(QString(property).replace(u'-', u'_')).toDouble();
    // Rounded so that repeated steps of 0.1 come back to exactly 1.
    const double next = std::round(qBound(minimum, current + delta, maximum) * 1000.0) / 1000.0;
    // Shown at once: a held key must build on its own last step, not on
    // whatever mpv has confirmed so far.
    m_adjusted.insert(QString(property).replace(u'-', u'_'));
    set(property, next);
}

void PlaybackController::cycle(const QString &property)
{
    command({QStringLiteral("cycle"), property});
}

void PlaybackController::load(const QString &media, double startAt)
{
    if (!m_mpv || media.isEmpty())
        return;
    m_mediaPath = media;
    m_opening = true;
    ++m_generation;
    if (m_awaitingRenderer)
        m_pendingStart = startAt;
    else
        sendLoad(startAt);
    m_position = startAt;
    m_duration = 0;
    emit mediaPathChanged();
    emit positionChanged();
    emit durationChanged();
    emit stateChanged();
}

void PlaybackController::sendLoad(double startAt)
{
    clearLoop();
    set(QStringLiteral("pause"), false);
    // mpv recognises playlists by their content, whatever the file is called, so
    // a "video" could otherwise name web addresses or other files to open. Web
    // pages and live streams do need to refer to their parts.
    const bool web = !m_mediaPath.startsWith(u'/');
    command({QStringLiteral("loadfile"), m_mediaPath, QStringLiteral("replace"), QStringLiteral("-1"),
             QStringLiteral("start=%1,access-references=%2")
                 .arg(QString::number(startAt, 'f', 3), web ? QStringLiteral("yes") : QStringLiteral("no"))});
}

// A web page can turn into a playlist, whose entries mpv opens by itself. Before
// 0.42, mpv let a page smuggle in files of this computer and inputs that load
// libraries (CVE-2026-123095), so each address is checked here, whatever the version.
bool PlaybackController::mayOpen(const QString &address) const
{
    if (!hasMedia())
        return false;
    if (address == m_mediaPath)
        return true;
    if (m_mediaPath.startsWith(u'/'))
        return false;
    const auto starts = [&address](QLatin1StringView scheme) { return address.startsWith(scheme, Qt::CaseInsensitive); };
    // ytdl:// is how mpv's script marks what yt-dlp has to look up.
    return starts(QLatin1StringView("http://")) || starts(QLatin1StringView("https://"))
        || starts(QLatin1StringView("ytdl://"));
}

// mpv waits until the hook is continued, so the answer cannot come too late.
void PlaybackController::checkAddress(quint64 hook)
{
    char *address = mpv_get_property_string(m_mpv, "stream-open-filename");
    if (!mayOpen(QString::fromUtf8(address))) {
        qWarning("Refused an address that was not asked for");
        // Nothing handles this, so mpv reports a failure and goes on.
        if (mpv_set_property_string(m_mpv, "stream-open-filename", "refused://") < 0)
            mpv_command_string(m_mpv, "stop");
    }
    mpv_free(address);
    // mpv's yt-dlp script comes next, so it is kept waiting until yt-dlp is known
    // to be safe. It leaves the files of this computer alone.
    if (m_ytDlp == YtDlp::Decided || m_ytDlpPath.isEmpty() || m_mediaPath.startsWith(u'/')) {
        mpv_hook_continue(m_mpv, hook);
        return;
    }
    m_waitingHook = hook;
    if (m_ytDlp == YtDlp::Unchecked)
        checkYtDlp();
}

// Some distributions keep a yt-dlp for years.
void PlaybackController::checkYtDlp()
{
    m_ytDlp = YtDlp::Checking;
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process] {
        ytDlpChecked(process->readAllStandardOutput());
        process->deleteLater();
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            ytDlpChecked({});
            process->deleteLater();
        }
    });
    // One that hangs must not keep the player waiting for ever.
    QTimer::singleShot(20000, process, &QProcess::kill);
    process->start(m_ytDlpPath, {QStringLiteral("--ignore-config"), QStringLiteral("--version")});
}

void PlaybackController::ytDlpChecked(const QByteArray &version)
{
    const QDate date = QDate::fromString(QString::fromLatin1(version.trimmed().left(10)), QStringLiteral("yyyy.MM.dd"));
    // The first release without CVE-2026-50023 and the holes before it.
    if (date.isValid() && date >= QDate(2026, 6, 9)) {
        m_ytDlp = YtDlp::Decided;
        mpv_hook_continue(m_mpv, m_waitingHook);
        return;
    }
    emit ytDlpRefused(date.isValid() ? date.year() : 0);
    mpv_set_property_string(m_mpv, "ytdl", "no");
    openWithoutYtDlp();
}

// mpv ends its script in its own time, and the script would still run yt-dlp
// until then. A message can't be delivered once it has gone. Direct streams
// play without it.
void PlaybackController::openWithoutYtDlp()
{
    const char *message[] = {"script-message-to", "ytdl_hook", "playfern-still-there", nullptr};
    if (mpv_command(m_mpv, message) >= 0) {
        QTimer::singleShot(10, this, &PlaybackController::openWithoutYtDlp);
        return;
    }
    m_ytDlp = YtDlp::Decided;
    mpv_hook_continue(m_mpv, m_waitingHook);
}

void PlaybackController::rendererReady()
{
    m_awaitingRenderer = false;
    if (m_pendingStart >= 0 && hasMedia())
        sendLoad(m_pendingStart);
    m_pendingStart = -1;
}

void PlaybackController::togglePause()
{
    if (!hasMedia())
        return;
    if (m_state->value(QStringLiteral("eof_reached")).toBool()) {
        seek(0);
        setPaused(false);
        return;
    }
    cycle(QStringLiteral("pause"));
}

void PlaybackController::setPaused(bool paused)
{
    set(QStringLiteral("pause"), paused);
}

void PlaybackController::stop()
{
    emit stopping();
    command({QStringLiteral("stop")});
    m_mediaPath.clear();
    m_position = 0;
    m_duration = 0;
    emit mediaPathChanged();
    emit positionChanged();
    emit durationChanged();
    emit stateChanged();
}

void PlaybackController::seek(double seconds, bool exact)
{
    if (hasMedia())
        command({QStringLiteral("seek"), QString::number(qMax(0.0, seconds), 'f', 3),
                 exact ? QStringLiteral("absolute+exact") : QStringLiteral("absolute+keyframes")});
}

void PlaybackController::seekRelative(double seconds)
{
    if (hasMedia())
        command({QStringLiteral("seek"), QString::number(seconds, 'f', 3), QStringLiteral("relative+exact")});
}

void PlaybackController::stepFrame(bool forward)
{
    if (hasVideo())
        command({forward ? QStringLiteral("frame-step") : QStringLiteral("frame-back-step")});
}

void PlaybackController::stepChapter(int direction)
{
    if (hasMedia())
        command({QStringLiteral("add"), QStringLiteral("chapter"), QString::number(direction)});
}

void PlaybackController::addSubtitle(const QString &path)
{
    if (hasMedia() && !path.isEmpty())
        command({QStringLiteral("sub-add"), path, QStringLiteral("select")});
}

void PlaybackController::screenshot(bool withSubtitles)
{
    if (!hasVideo())
        return;
    const QDir folder(QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + QStringLiteral("/Playfern"));
    if (!folder.mkpath(QStringLiteral("."))) {
        emit errorOccurred(tr("Could not create %1").arg(folder.path()));
        return;
    }
    m_screenshotPath = folder.filePath(
        QStringLiteral("playfern-%1.png").arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss-zzz"))));
    command({QStringLiteral("screenshot-to-file"), m_screenshotPath,
             withSubtitles ? QStringLiteral("subtitles") : QStringLiteral("video")}, screenshotReply);
}

void PlaybackController::setLoopStart()
{
    if (hasMedia())
        set(QStringLiteral("ab-loop-a"), QString::number(m_position, 'f', 3));
}

void PlaybackController::setLoopEnd()
{
    if (hasMedia())
        set(QStringLiteral("ab-loop-b"), QString::number(m_position, 'f', 3));
}

void PlaybackController::clearLoop()
{
    set(QStringLiteral("ab-loop-a"), QStringLiteral("no"));
    set(QStringLiteral("ab-loop-b"), QStringLiteral("no"));
}

void PlaybackController::setEqualizer(const QVariantList &gains)
{
    if (gains.size() != equalizerBands)
        return;
    QVariantList clean;
    for (const QVariant &gain : gains)
        clean.append(qBound(-12.0, gain.toDouble(), 12.0));
    if (clean == m_equalizer)
        return;
    m_equalizer = clean;
    applyAudioFilters();
}

void PlaybackController::setNormalize(bool enabled)
{
    if (enabled == m_normalize)
        return;
    m_normalize = enabled;
    applyAudioFilters();
}

void PlaybackController::applyAudioFilters()
{
    QStringList filters;
    double highest = 0;
    for (int i = 0; i < equalizerBands; ++i) {
        const double gain = m_equalizer.at(i).toDouble();
        highest = qMax(highest, gain);
        if (gain != 0)
            filters.append(QStringLiteral("equalizer=f=%1:t=o:w=1:g=%2").arg(bandFrequencies[i]).arg(gain, 0, 'f', 1));
    }
    // Room for the loudest band, so boosting never clips.
    if (highest > 0)
        filters.prepend(QStringLiteral("volume=%1dB").arg(-highest, 0, 'f', 1));
    if (m_normalize)
        filters.append(QStringLiteral("dynaudnorm=f=250:g=15:p=0.9"));
    set(QStringLiteral("af"), filters.isEmpty() ? QString() : QStringLiteral("lavfi=[%1]").arg(filters.join(u',')));
    emit audioFiltersChanged();
}
