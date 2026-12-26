#include "Thumbnailer.h"

#include <QElapsedTimer>
#include <QPainter>

#include <mpv/client.h>
#include <mpv/render.h>

namespace {

constexpr int thumbnailWidth = 208;
constexpr int thumbnailHeight = 117;

void sendCommand(mpv_handle *mpv, const QList<QByteArray> &arguments)
{
    QList<const char *> pointers;
    for (const QByteArray &argument : arguments)
        pointers.append(argument.constData());
    pointers.append(nullptr);
    mpv_command_async(mpv, 0, pointers.data());
}

// Waits for an event, so a file that never opens cannot hold the thread.
bool waitFor(mpv_handle *mpv, mpv_event_id wanted, int milliseconds)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < milliseconds) {
        const mpv_event *event = mpv_wait_event(mpv, 0.05);
        if (event->event_id == wanted)
            return true;
        if (event->event_id == MPV_EVENT_END_FILE
            && static_cast<mpv_event_end_file *>(event->data)->reason == MPV_END_FILE_REASON_ERROR)
            return false;
    }
    return false;
}

} // namespace

Thumbnailer::~Thumbnailer()
{
    {
        QMutexLocker lock(&m_mutex);
        m_quit = true;
        m_wake.wakeOne();
    }
    wait();
}

void Thumbnailer::request(const QString &path, double seconds)
{
    QMutexLocker lock(&m_mutex);
    m_path = path;
    m_seconds = seconds;
    m_pending = true;
    m_wake.wakeOne();
    if (!isRunning())
        start(QThread::LowPriority);
}

QImage Thumbnailer::image() const
{
    QMutexLocker lock(&m_mutex);
    return m_image;
}

void Thumbnailer::run()
{
    mpv_handle *mpv = mpv_create();
    if (!mpv)
        return;
    const char *const options[][2] = {
        {"config", "no"}, {"load-scripts", "no"}, {"terminal", "no"}, {"ytdl", "no"},
        {"vo", "libmpv"}, {"aid", "no"}, {"sid", "no"}, {"pause", "yes"}, {"idle", "yes"},
        {"keep-open", "yes"}, {"hr-seek", "no"}, {"hwdec", "no"}, {"vd-lavc-threads", "2"},
        {"vd-lavc-skiploopfilter", "all"}, {"demuxer-max-bytes", "8MiB"}, {"demuxer-readahead-secs", "0"},
        {"access-references", "no"}, {"sws-fast", "yes"}, {"sub-auto", "no"}, {"osd-level", "0"},
    };
    for (const auto &option : options)
        mpv_set_option_string(mpv, option[0], option[1]);

    mpv_render_context *context = nullptr;
    mpv_render_param createParams[] = {
        {MPV_RENDER_PARAM_API_TYPE, const_cast<char *>(MPV_RENDER_API_TYPE_SW)},
        {MPV_RENDER_PARAM_INVALID, nullptr},
    };
    if (mpv_initialize(mpv) < 0 || mpv_render_context_create(&context, mpv, createParams) < 0) {
        mpv_terminate_destroy(mpv);
        return;
    }

    QString loaded;
    while (true) {
        QString path;
        double seconds;
        {
            QMutexLocker lock(&m_mutex);
            while (!m_pending && !m_quit)
                m_wake.wait(&m_mutex);
            if (m_quit)
                break;
            path = m_path;
            seconds = m_seconds;
            m_pending = false;
        }

        if (path != loaded) {
            loaded.clear();
            sendCommand(mpv, {"loadfile", path.toUtf8(), "replace"});
            if (!waitFor(mpv, MPV_EVENT_FILE_LOADED, 3000))
                continue;
            loaded = path;
        }
        while (mpv_wait_event(mpv, 0)->event_id != MPV_EVENT_NONE) { }
        sendCommand(mpv, {"seek", QByteArray::number(seconds, 'f', 3), "absolute+keyframes"});

        QElapsedTimer timer;
        timer.start();
        bool arrived = false;
        while (!arrived && timer.elapsed() < 1500) {
            arrived = mpv_wait_event(mpv, 0.01)->event_id == MPV_EVENT_PLAYBACK_RESTART;
            // Frames must be taken for the seek to finish.
            if (mpv_render_context_update(context) & MPV_RENDER_UPDATE_FRAME) {
                int skip = 1;
                int block = 0;
                mpv_render_param skipParams[] = {{MPV_RENDER_PARAM_SKIP_RENDERING, &skip},
                                                 {MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME, &block},
                                                 {MPV_RENDER_PARAM_INVALID, nullptr}};
                mpv_render_context_render(context, skipParams);
            }
        }
        if (!arrived)
            continue;

        QImage image(thumbnailWidth, thumbnailHeight, QImage::Format_RGB32);
        int size[] = {image.width(), image.height()};
        size_t stride = static_cast<size_t>(image.bytesPerLine());
        int block = 0;
        mpv_render_param params[] = {
            {MPV_RENDER_PARAM_SW_SIZE, size},
            {MPV_RENDER_PARAM_SW_FORMAT, const_cast<char *>("bgr0")},
            {MPV_RENDER_PARAM_SW_STRIDE, &stride},
            {MPV_RENDER_PARAM_SW_POINTER, image.bits()},
            {MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME, &block},
            {MPV_RENDER_PARAM_INVALID, nullptr},
        };
        if (mpv_render_context_render(context, params) < 0)
            continue;
        {
            QMutexLocker lock(&m_mutex);
            // mpv leaves the unused fourth byte at zero, which Qt can take for
            // full transparency; this format does not have one.
            m_image = image.convertToFormat(QImage::Format_RGB888);
        }
        emit imageChanged();
    }

    mpv_render_context_free(context);
    mpv_terminate_destroy(mpv);
}

void ThumbnailItem::setSource(Thumbnailer *source)
{
    if (source == m_source)
        return;
    if (m_source)
        m_source->disconnect(this);
    m_source = source;
    if (m_source)
        connect(m_source, &Thumbnailer::imageChanged, this, [this] { update(); });
    emit sourceChanged();
    update();
}

void ThumbnailItem::paint(QPainter *painter)
{
    if (m_source)
        painter->drawImage(QRectF(0, 0, width(), height()), m_source->image());
}
