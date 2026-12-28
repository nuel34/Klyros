#pragma once

#include "History.h"
#include "PlaybackController.h"
#include "Playlist.h"

#include <QSettings>
#include <QTimer>
#include <QUrl>

// Ties playback, the playlist, history and saved settings together.
class Session : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(QString title READ title NOTIFY titleChanged)
    Q_PROPERTY(QVariantList bookmarks READ bookmarks NOTIFY bookmarksChanged)
    Q_PROPERTY(QVariantList recent READ recent NOTIFY recentChanged)
    Q_PROPERTY(bool rememberHistory READ rememberHistory WRITE setRememberHistory NOTIFY rememberHistoryChanged)

public:
    // `folder` holds settings.ini and history.json.
    Session(PlaybackController *playback, Playlist *playlist, const QString &folder, QObject *parent = nullptr);
    ~Session() override;

    // Moves what the player saved under its former name, unless there is
    // something under the new one already.
    static void adoptFolder(const QString &former, const QString &folder);

    QString title() const;
    QVariantList bookmarks() const;
    QVariantList recent() const;
    bool rememberHistory() const { return m_rememberHistory; }
    void setRememberHistory(bool remember);

    // Files, folders, playlists, subtitles or web addresses, as given by the
    // command line, a drop, or the file picker.
    Q_INVOKABLE void open(const QStringList &items);
    Q_INVOKABLE void openUrls(const QList<QUrl> &urls);
    Q_INVOKABLE void add(const QStringList &items);
    Q_INVOKABLE void addUrls(const QList<QUrl> &urls);
    Q_INVOKABLE bool openAddress(const QString &address);
    Q_INVOKABLE void play(int row);
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void toggleBookmark();
    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE void savePlaylist(const QString &path);
    Q_INVOKABLE QVariant setting(const QString &name, const QVariant &fallback) const;
    Q_INVOKABLE void saveSetting(const QString &name, const QVariant &value);

signals:
    void titleChanged();
    void bookmarksChanged();
    void recentChanged();
    void rememberHistoryChanged();
    void notice(const QString &text);

private:
    static QStringList fromUrls(const QList<QUrl> &urls);
    QStringList expand(const QStringList &items, QStringList *subtitles) const;
    void rememberPosition();
    void checkYtDlp();
    void restoreSettings();
    void storeSettings();

    PlaybackController *m_playback;
    Playlist *m_playlist;
    QSettings m_settings;
    History m_history;
    QTimer m_autosave;
    QStringList m_pendingSubtitles;
    bool m_rememberHistory = true;
    int m_failures = 0;
    bool m_ytDlpChecked = false;
};
