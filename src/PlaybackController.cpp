#include "PlaybackController.h"

#include <QFileInfo>
#include <QTimer>
#include <QUrl>

#include <mpv/client.h>

PlaybackController::PlaybackController(QObject *parent)
    : QObject(parent)
{
    m_mpv = mpv_create();
    if (!m_mpv) {
        emit errorOccurred(QStringLiteral("Unable to create libmpv."));
        return;
    }

    const struct Option {
        const char *name;
        const char *value;
    } options[] = {
        {"config", "no"},
        {"load-scripts", "no"},
        {"terminal", "no"},
        {"msg-level", "all=warn"},
        {"audio-display", "no"},
        {"vo", "libmpv"},
        {"keep-open", "yes"},
    };

    for (const Option &option : options) {
        if (mpv_set_option_string(m_mpv, option.name, option.value) < 0) {
            emit errorOccurred(QStringLiteral("Unable to set required libmpv option."));
            mpv_destroy(m_mpv);
            m_mpv = nullptr;
            return;
        }
    }

    if (mpv_initialize(m_mpv) < 0) {
        emit errorOccurred(QStringLiteral("Unable to initialize libmpv."));
        mpv_destroy(m_mpv);
        m_mpv = nullptr;
        return;
    }

    mpv_observe_property(m_mpv, 0, "time-pos", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 0, "duration", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 0, "pause", MPV_FORMAT_FLAG);

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this]() {
        while (m_mpv) {
            mpv_event *event = mpv_wait_event(m_mpv, 0);
            if (!event || event->event_id == MPV_EVENT_NONE)
                break;
            if (event->event_id == MPV_EVENT_PROPERTY_CHANGE) {
                auto *change = static_cast<mpv_event_property *>(event->data);
                if (!change->data)
                    continue;
                if (qstrcmp(change->name, "time-pos") == 0) {
                    m_position = *static_cast<double *>(change->data);
                    emit positionChanged();
                } else if (qstrcmp(change->name, "duration") == 0) {
                    m_duration = *static_cast<double *>(change->data);
                    emit durationChanged();
                } else if (qstrcmp(change->name, "pause") == 0) {
                    m_playing = !*static_cast<int *>(change->data);
                    emit stateChanged();
                }
            } else if (event->event_id == MPV_EVENT_END_FILE) {
                auto *endFile = static_cast<mpv_event_end_file *>(event->data);
                if (endFile && endFile->reason == MPV_END_FILE_REASON_ERROR) {
                    const char *message = mpv_error_string(endFile->error);
                    emit errorOccurred(message ? QString::fromUtf8(message) : QStringLiteral("libmpv error."));
                }
            }
        }
    });
    timer->start(16);
}

PlaybackController::~PlaybackController()
{
    if (m_mpv)
        mpv_destroy(m_mpv);
}

bool PlaybackController::playing() const { return m_playing; }
double PlaybackController::position() const { return m_position; }
double PlaybackController::duration() const { return m_duration; }
QString PlaybackController::mediaPath() const { return m_mediaPath; }
mpv_handle *PlaybackController::mpvHandle() const { return m_mpv; }

void PlaybackController::open(const QString &path)
{
    if (!m_mpv || path.isEmpty())
        return;
    const QByteArray utf8 = QFileInfo(path).absoluteFilePath().toUtf8();
    const char *args[] = {"loadfile", utf8.constData(), "replace", nullptr};
    if (mpv_command(m_mpv, args) >= 0) {
        m_mediaPath = QFileInfo(path).absoluteFilePath();
        emit mediaPathChanged();
    }
}

void PlaybackController::openUrl(const QUrl &url)
{
    if (!url.isValid() || url.isEmpty()) {
        emit errorOccurred(QStringLiteral("Invalid media URL."));
        return;
    }
    if (!url.isLocalFile()) {
        emit errorOccurred(QStringLiteral("Remote media URLs are not supported."));
        return;
    }
    open(url.toLocalFile());
}

void PlaybackController::togglePause()
{
    if (!m_mpv)
        return;
    int paused = m_playing ? 1 : 0;
    mpv_set_property(m_mpv, "pause", MPV_FORMAT_FLAG, &paused);
}

void PlaybackController::stop()
{
    if (!m_mpv)
        return;
    const char *args[] = {"stop", nullptr};
    mpv_command(m_mpv, args);
}

void PlaybackController::seek(double seconds)
{
    if (!m_mpv)
        return;
    mpv_set_property(m_mpv, "time-pos", MPV_FORMAT_DOUBLE, &seconds);
}
