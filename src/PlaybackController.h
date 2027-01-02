#pragma once

#include <QObject>
#include <QQmlPropertyMap>
#include <QSet>
#include <QString>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

struct mpv_handle;
struct mpv_event;

// Owns the libmpv core. Every call into mpv is asynchronous, so a slow file or
// network stream never freezes the window; results come back as observed
// properties in `state`, whose keys are mpv's names with '-' written as '_'.
class PlaybackController : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(QQmlPropertyMap *state READ state CONSTANT)
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool playing READ playing NOTIFY stateChanged)
    Q_PROPERTY(bool hasMedia READ hasMedia NOTIFY stateChanged)
    Q_PROPERTY(bool hasVideo READ hasVideo NOTIFY stateChanged)
    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(double duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(QString mediaPath READ mediaPath NOTIFY mediaPathChanged)
    Q_PROPERTY(QVariantList equalizer READ equalizer NOTIFY audioFiltersChanged)
    Q_PROPERTY(bool normalize READ normalize NOTIFY audioFiltersChanged)

public:
    // An empty audio output lets mpv choose; tests pass "null".
    explicit PlaybackController(const QString &audioOutput = {}, QObject *parent = nullptr);
    ~PlaybackController() override;

    static constexpr int equalizerBands = 10;

    QQmlPropertyMap *state() { return m_state; }
    bool available() const { return m_mpv != nullptr; }
    bool playing() const;
    bool hasMedia() const { return !m_mediaPath.isEmpty(); }
    bool hasVideo() const { return m_hasVideo; }
    double position() const { return m_position; }
    double duration() const { return m_duration; }
    QString mediaPath() const { return m_mediaPath; }
    QVariantList equalizer() const { return m_equalizer; }
    bool normalize() const { return m_normalize; }
    mpv_handle *mpvHandle() const { return m_mpv; }

    // `media` is an absolute path or an already validated URL.
    void load(const QString &media, double startAt = 0);

    // mpv drops the picture of a file that starts before there is a surface to
    // draw on. A video item announces itself, and loading waits until it is ready.
    void expectRenderer() { m_awaitingRenderer = true; }
    void rendererReady();

    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void setPaused(bool paused);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void seek(double seconds, bool exact = true);
    Q_INVOKABLE void seekRelative(double seconds);
    Q_INVOKABLE void stepFrame(bool forward);
    Q_INVOKABLE void stepChapter(int direction);
    Q_INVOKABLE void set(const QString &property, const QVariant &value);
    Q_INVOKABLE void adjust(const QString &property, double delta, double minimum, double maximum);
    Q_INVOKABLE void cycle(const QString &property);
    Q_INVOKABLE void addSubtitle(const QString &path);
    Q_INVOKABLE void screenshot(bool withSubtitles);
    Q_INVOKABLE void setLoopStart();
    Q_INVOKABLE void setLoopEnd();
    Q_INVOKABLE void clearLoop();
    Q_INVOKABLE void setEqualizer(const QVariantList &gains);
    Q_INVOKABLE void setNormalize(bool enabled);

signals:
    void stateChanged();
    void positionChanged();
    void durationChanged();
    void mediaPathChanged();
    void audioFiltersChanged();
    void frameReady();
    void mediaLoaded();
    void endReached();
    void stopping(); // While the position is still known.
    void loadFailed(const QString &message);
    void errorOccurred(const QString &message);
    // It is from `year`, or 0 if it does not tell its version.
    void ytDlpRefused(int year);
    void screenshotSaved(const QString &path);

private:
    void command(const QStringList &arguments, quint64 id = 0);
    void processEvents();
    void handleProperty(const QString &name, const QVariant &value);
    void applyAudioFilters();
    void sendLoad(double startAt);
    bool mayOpen(const QString &address) const;
    void checkAddress(quint64 hook);
    void checkYtDlp();
    void ytDlpChecked(const QByteArray &version);
    void openWithoutYtDlp();

    enum class YtDlp { Unchecked, Checking, Decided };

    mpv_handle *m_mpv = nullptr;
    QString m_ytDlpPath; // Empty without one.
    YtDlp m_ytDlp = YtDlp::Unchecked;
    quint64 m_waitingHook = 0;
    QQmlPropertyMap *m_state;
    QSet<QString> m_adjusted; // Shown before mpv confirms them.
    bool m_hasVideo = false;
    bool m_awaitingRenderer = false;
    double m_pendingStart = -1;
    // While a file is opening, mpv may still report the previous one's position.
    bool m_opening = false;
    quint64 m_generation = 0;
    double m_position = 0.0;
    double m_duration = 0.0;
    QString m_mediaPath;
    QString m_screenshotPath;
    QVariantList m_equalizer;
    bool m_normalize = false;
};
