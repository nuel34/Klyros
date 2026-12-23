#pragma once

#include <QObject>
#include <QString>
#include <QUrl>

struct mpv_handle;

class PlaybackController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool playing READ playing NOTIFY stateChanged)
    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(double duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(QString mediaPath READ mediaPath NOTIFY mediaPathChanged)

public:
    explicit PlaybackController(QObject *parent = nullptr);
    ~PlaybackController() override;

    bool playing() const;
    double position() const;
    double duration() const;
    QString mediaPath() const;

    mpv_handle *mpvHandle() const;

    Q_INVOKABLE void open(const QString &path);
    Q_INVOKABLE void openUrl(const QUrl &url);
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void seek(double seconds);

signals:
    void stateChanged();
    void positionChanged();
    void durationChanged();
    void mediaPathChanged();
    void errorOccurred(const QString &message);

private:
    mpv_handle *m_mpv = nullptr;
    bool m_playing = false;
    double m_position = 0.0;
    double m_duration = 0.0;
    QString m_mediaPath;
};
