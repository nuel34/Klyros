#include "Session.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

namespace {

// Settings that belong to the person rather than to one file.
const char *const savedProperties[] = {"volume", "mute", "hwdec", "sub-scale", "sub-pos", "audio-device"};

QString key(const char *property)
{
    return QString::fromLatin1(property).replace(u'-', u'_');
}

} // namespace

Session::Session(PlaybackController *playback, Playlist *playlist, const QString &folder, QObject *parent)
    : QObject(parent)
    , m_playback(playback)
    , m_playlist(playlist)
    , m_settings(folder + QStringLiteral("/settings.ini"), QSettings::IniFormat)
    , m_history(folder + QStringLiteral("/history.json"))
{
    restoreSettings();

    connect(playback, &PlaybackController::mediaLoaded, this, [this] {
        m_failures = 0;
        for (const QString &subtitle : std::as_const(m_pendingSubtitles))
            m_playback->addSubtitle(subtitle);
        m_pendingSubtitles.clear();
    });
    connect(playback, &PlaybackController::stopping, this, &Session::rememberPosition);
    connect(playback, &PlaybackController::endReached, this, [this] {
        rememberPosition();
        const int row = m_playlist->nextRow(true);
        if (row >= 0)
            play(row);
    });
    connect(playback, &PlaybackController::loadFailed, this, [this](const QString &reason) {
        emit notice(tr("Cannot play %1: %2").arg(Playlist::titleFor(m_playback->mediaPath()), reason));
        // Skip past a broken file, but stop once the whole list has failed.
        const int row = m_playlist->nextRow(false);
        if (++m_failures < m_playlist->count() && row >= 0)
            play(row);
        else
            m_playback->stop();
    });
    connect(playback, &PlaybackController::mediaPathChanged, this, &Session::titleChanged);
    connect(playback->state(), &QQmlPropertyMap::valueChanged, this, [this](const QString &name) {
        if (name == u"media_title")
            emit titleChanged();
    });

    // Only while playing, so an idle window never wakes the processor.
    m_autosave.setInterval(15000);
    connect(&m_autosave, &QTimer::timeout, this, &Session::rememberPosition);
    connect(playback, &PlaybackController::stateChanged, this, [this] {
        if (m_playback->playing() && !m_autosave.isActive()) {
            m_autosave.start();
        } else if (!m_playback->playing() && m_autosave.isActive()) {
            m_autosave.stop();
            rememberPosition();
        }
    });
}

Session::~Session()
{
    rememberPosition();
    storeSettings();
    m_settings.sync();
    QFile::setPermissions(m_settings.fileName(), QFile::ReadOwner | QFile::WriteOwner);
}

void Session::adoptFolder(const QString &former, const QString &folder)
{
    // Moved, not copied: a forgotten copy would outlive "Clear history".
    if (!QFileInfo::exists(folder) && QFileInfo(former).isDir() && !QDir().rename(former, folder))
        qWarning("Could not take over the settings in %s", qUtf8Printable(former));
}

QString Session::title() const
{
    if (!m_playback->hasMedia())
        return {};
    // A web page's address says little, so its title is used once it is known.
    const QString name = m_playback->state()->value(QStringLiteral("media_title")).toString();
    // Without one, mpv repeats the address, whose query may hold a private token.
    const QString address = m_playback->mediaPath();
    if (Playlist::isWebAddress(address) && !name.isEmpty() && !address.contains(name)
        && !QUrl::fromPercentEncoding(address.toUtf8()).contains(name))
        return name;
    return Playlist::titleFor(m_playback->mediaPath());
}

QVariantList Session::bookmarks() const
{
    QVariantList list;
    for (double mark : m_history.bookmarks(m_playback->mediaPath()))
        list.append(mark);
    return list;
}

QVariantList Session::recent() const
{
    QVariantList list;
    for (const QString &media : m_history.recent(12))
        list.append(QVariantMap{{"media", media}, {"title", Playlist::titleFor(media)}});
    return list;
}

void Session::setRememberHistory(bool remember)
{
    if (remember == m_rememberHistory)
        return;
    m_rememberHistory = remember;
    emit rememberHistoryChanged();
}

QStringList Session::expand(const QStringList &items, QStringList *subtitles) const
{
    QStringList media;
    for (const QString &item : items) {
        if (Playlist::isWebAddress(item)) {
            media.append(item.trimmed());
            continue;
        }
        const QFileInfo file(item);
        const QString path = QDir::cleanPath(file.absoluteFilePath());
        if (file.isDir())
            media.append(Playlist::folderMedia(path));
        else if (!file.isFile())
            continue;
        else if (Playlist::isSubtitleFile(path))
            subtitles->append(path);
        else if (Playlist::isPlaylistFile(path))
            media.append(Playlist::readM3u(path));
        else
            media.append(path); // Any other name was chosen on purpose; let mpv judge it.
    }
    return media;
}

void Session::open(const QStringList &items)
{
    QStringList subtitles;
    const QStringList media = expand(items, &subtitles);
    if (media.isEmpty()) {
        if (subtitles.isEmpty()) {
            emit notice(tr("Nothing playable there"));
        } else if (m_playback->hasMedia()) {
            for (const QString &subtitle : std::as_const(subtitles))
                m_playback->addSubtitle(subtitle);
            emit notice(tr("Subtitles added"));
        } else {
            emit notice(tr("Open a video before adding subtitles"));
        }
        return;
    }

    m_pendingSubtitles = subtitles;
    const QString first = media.first();
    // One file brings the rest of its folder along, so Next is the next episode.
    if (media.size() == 1 && items.size() - subtitles.size() == 1 && Playlist::isMediaFile(first)
        && !Playlist::isWebAddress(first) && QFileInfo(items.first()).isFile()
        && !Playlist::isPlaylistFile(items.first()))
        m_playlist->replace(Playlist::folderMedia(QFileInfo(first).path()));
    else
        m_playlist->replace(media);
    m_failures = 0;
    play(qMax(0, m_playlist->indexOf(first)));
}

QStringList Session::fromUrls(const QList<QUrl> &urls)
{
    QStringList items;
    for (const QUrl &url : urls)
        items.append(url.isLocalFile() ? url.toLocalFile() : url.toString(QUrl::FullyEncoded));
    return items;
}

void Session::openUrls(const QList<QUrl> &urls)
{
    open(fromUrls(urls));
}

void Session::addUrls(const QList<QUrl> &urls)
{
    add(fromUrls(urls));
}

void Session::add(const QStringList &items)
{
    QStringList subtitles;
    m_playlist->append(expand(items, &subtitles));
}

bool Session::openAddress(const QString &address)
{
    if (!Playlist::isWebAddress(address)) {
        emit notice(tr("Only http and https addresses can be opened"));
        return false;
    }
    open({address.trimmed()});
    return true;
}

void Session::play(int row)
{
    const QString media = m_playlist->mediaAt(row);
    if (media.isEmpty())
        return;
    rememberPosition();
    const double resume = m_rememberHistory ? m_history.resumePosition(media) : 0;
    m_playlist->setCurrent(row);
    m_playback->load(media, resume);
    if (Playlist::isWebAddress(media))
        checkYtDlp();
    if (resume > 0)
        emit notice(tr("Resumed where you left off. Press Home to start over"));
    emit bookmarksChanged();
}

// Web pages are looked up with yt-dlp, which some distributions keep for years.
void Session::checkYtDlp()
{
    const QString program = QStandardPaths::findExecutable(QStringLiteral("yt-dlp"));
    if (m_ytDlpChecked || program.isEmpty())
        return;
    m_ytDlpChecked = true;
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process] {
        const QString version = QString::fromLatin1(process->readAllStandardOutput()).trimmed().left(10);
        const QDate date = QDate::fromString(version, QStringLiteral("yyyy.MM.dd"));
        // The first release without CVE-2026-50023 and the holes before it.
        if (date.isValid() && date < QDate(2026, 6, 9))
            emit notice(tr("Your yt-dlp is from %1 and has known security holes. Please update it").arg(date.year()));
        process->deleteLater();
    });
    connect(process, &QProcess::errorOccurred, process, [process](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            process->deleteLater();
    });
    process->start(program, {QStringLiteral("--ignore-config"), QStringLiteral("--version")});
}

void Session::next()
{
    const int row = m_playlist->nextRow(false);
    if (row >= 0)
        play(row);
}

void Session::previous()
{
    const int row = m_playlist->previousRow();
    if (row >= 0)
        play(row);
}

void Session::toggleBookmark()
{
    if (!m_playback->hasMedia())
        return;
    // An address can carry a password or a private token, so it is never saved.
    if (Playlist::isWebAddress(m_playback->mediaPath())) {
        emit notice(tr("Bookmarks are kept only for files on this computer"));
        return;
    }
    const bool added = m_history.toggleBookmark(m_playback->mediaPath(), m_playback->position());
    m_history.save();
    emit notice(added ? tr("Bookmark added") : tr("Bookmark removed"));
    emit bookmarksChanged();
}

void Session::clearHistory()
{
    m_history.clear();
    m_history.save();
    emit recentChanged();
    emit bookmarksChanged();
    emit notice(tr("History cleared"));
}

void Session::savePlaylist(const QString &path)
{
    if (path.isEmpty())
        return;
    const QString file = Playlist::isPlaylistFile(path) ? path : path + QStringLiteral(".m3u8");
    emit notice(Playlist::writeM3u(file, m_playlist->media()) ? tr("Playlist saved") : tr("Could not save the playlist"));
}

void Session::rememberPosition()
{
    if (!m_rememberHistory || !m_playback->hasMedia() || m_playback->duration() <= 0)
        return;
    // An address can carry a password or a private token.
    if (Playlist::isWebAddress(m_playback->mediaPath()))
        return;
    m_history.setPosition(m_playback->mediaPath(), m_playback->position(), m_playback->duration());
    m_history.save();
    emit recentChanged();
}

QVariant Session::setting(const QString &name, const QVariant &fallback) const
{
    const QVariant value = m_settings.value(QStringLiteral("interface/") + name, fallback);
    // INI files hold text, and the text "false" is true in QML.
    return fallback.typeId() == QMetaType::Bool ? QVariant(value.toBool()) : value;
}

void Session::saveSetting(const QString &name, const QVariant &value)
{
    m_settings.setValue(QStringLiteral("interface/") + name, value);
}

void Session::restoreSettings()
{
    for (const char *property : savedProperties) {
        const QVariant value = m_settings.value(QStringLiteral("player/") + key(property));
        if (value.isValid() && !value.toString().isEmpty())
            m_playback->set(QString::fromLatin1(property),
                            qstrcmp(property, "mute") == 0 ? QVariant(value.toBool()) : value);
    }
    m_playback->setEqualizer(m_settings.value(QStringLiteral("player/equalizer")).toList());
    m_playback->setNormalize(m_settings.value(QStringLiteral("player/normalize")).toBool());
    m_playlist->setRepeat(static_cast<Playlist::Repeat>(
        qBound(0, m_settings.value(QStringLiteral("player/repeat")).toInt(), 2)));
    m_playlist->setShuffle(m_settings.value(QStringLiteral("player/shuffle")).toBool());
    m_rememberHistory = m_settings.value(QStringLiteral("player/rememberHistory"), true).toBool();
}

void Session::storeSettings()
{
    for (const char *property : savedProperties) {
        const QVariant value = m_playback->state()->value(key(property));
        if (value.isValid())
            m_settings.setValue(QStringLiteral("player/") + key(property), value);
    }
    m_settings.setValue(QStringLiteral("player/equalizer"), m_playback->equalizer());
    m_settings.setValue(QStringLiteral("player/normalize"), m_playback->normalize());
    m_settings.setValue(QStringLiteral("player/repeat"), static_cast<int>(m_playlist->repeat()));
    m_settings.setValue(QStringLiteral("player/shuffle"), m_playlist->shuffle());
    m_settings.setValue(QStringLiteral("player/rememberHistory"), m_rememberHistory);
}
