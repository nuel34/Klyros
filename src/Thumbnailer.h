#pragma once

#include <QImage>
#include <QMutex>
#include <QQuickPaintedItem>
#include <QThread>
#include <QWaitCondition>

// Small previews for the seek bar, decoded by a second, silent mpv on its own
// thread. It starts with the first preview, so unused it costs nothing.
class Thumbnailer : public QThread
{
    Q_OBJECT
    QML_ANONYMOUS

public:
    using QThread::QThread;
    ~Thumbnailer() override;

    // Only the newest request matters; older ones are dropped.
    Q_INVOKABLE void request(const QString &path, double seconds);
    QImage image() const;

signals:
    void imageChanged();

protected:
    void run() override;

private:
    mutable QMutex m_mutex;
    QWaitCondition m_wake;
    QString m_path;
    double m_seconds = 0;
    bool m_pending = false;
    bool m_quit = false;
    QImage m_image;
};

class ThumbnailItem : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Thumbnailer *source READ source WRITE setSource NOTIFY sourceChanged)

public:
    using QQuickPaintedItem::QQuickPaintedItem;
    void paint(QPainter *painter) override;
    Thumbnailer *source() const { return m_source; }
    void setSource(Thumbnailer *source);

signals:
    void sourceChanged();

private:
    Thumbnailer *m_source = nullptr;
};
