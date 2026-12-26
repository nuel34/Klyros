#include "Playlist.h"

#include <QCollator>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QSet>
#include <QUrl>

#include <algorithm>

namespace {

bool hasSuffix(const QString &path, const QSet<QString> &suffixes)
{
    return suffixes.contains(QFileInfo(path).suffix().toLower());
}

void sortNaturally(QStringList &media)
{
    QCollator collator;
    // The C locale compares bytes and ignores the options below.
    if (collator.locale().language() == QLocale::C)
        collator.setLocale(QLocale(QLocale::English));
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::stable_sort(media.begin(), media.end(), [&collator](const QString &a, const QString &b) {
        return collator.compare(Playlist::titleFor(a), Playlist::titleFor(b)) < 0;
    });
}

} // namespace

int Playlist::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant Playlist::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    const Item &item = m_items.at(index.row());
    switch (role) {
    case MediaRole:
        return item.media;
    case Qt::DisplayRole:
    case TitleRole:
        return titleFor(item.media);
    case CurrentRole:
        return index.row() == m_current;
    default:
        return {};
    }
}

QHash<int, QByteArray> Playlist::roleNames() const
{
    return {{MediaRole, "media"}, {TitleRole, "title"}, {CurrentRole, "isCurrent"}};
}

void Playlist::setRepeat(Repeat repeat)
{
    if (repeat == m_repeat)
        return;
    m_repeat = repeat;
    emit modeChanged();
}

void Playlist::setShuffle(bool shuffle)
{
    if (shuffle == m_shuffle)
        return;
    m_shuffle = shuffle;
    for (int i = 0; i < count(); ++i)
        m_items[i].played = i == m_current;
    emit modeChanged();
}

void Playlist::setCurrent(int row)
{
    if (row < -1 || row >= count())
        return;
    if (row >= 0)
        m_items[row].played = true;
    if (row == m_current)
        return;
    m_current = row;
    if (count() > 0)
        emit dataChanged(index(0), index(count() - 1), {CurrentRole});
    emit currentChanged();
}

QString Playlist::mediaAt(int row) const
{
    return row >= 0 && row < count() ? m_items.at(row).media : QString();
}

QStringList Playlist::media() const
{
    QStringList list;
    for (const Item &item : m_items)
        list.append(item.media);
    return list;
}

int Playlist::indexOf(const QString &media) const
{
    for (int i = 0; i < count(); ++i) {
        if (m_items.at(i).media == media)
            return i;
    }
    return -1;
}

void Playlist::append(const QStringList &media)
{
    if (media.isEmpty())
        return;
    beginInsertRows({}, count(), count() + static_cast<int>(media.size()) - 1);
    for (const QString &item : media)
        m_items.append({item, false});
    endInsertRows();
    emit countChanged();
}

void Playlist::replace(const QStringList &media)
{
    beginResetModel();
    m_items.clear();
    for (const QString &item : media)
        m_items.append({item, false});
    m_current = -1;
    endResetModel();
    emit countChanged();
    emit currentChanged();
}

void Playlist::remove(int row)
{
    if (row < 0 || row >= count())
        return;
    beginRemoveRows({}, row, row);
    m_items.removeAt(row);
    endRemoveRows();
    if (row < m_current) {
        --m_current;
        emit currentChanged();
    } else if (row == m_current) {
        // What is playing carries on; Next then goes to the row that took its place.
        m_current = -1;
        emit currentChanged();
    }
    emit countChanged();
}

void Playlist::move(int from, int to)
{
    if (from == to || from < 0 || to < 0 || from >= count() || to >= count())
        return;
    if (!beginMoveRows({}, from, from, {}, to > from ? to + 1 : to))
        return;
    m_items.move(from, to);
    if (m_current == from)
        m_current = to;
    else if (from < m_current && to >= m_current)
        --m_current;
    else if (from > m_current && to <= m_current)
        ++m_current;
    endMoveRows();
    emit currentChanged();
}

void Playlist::clear()
{
    replace({});
}

void Playlist::sort()
{
    const QString playing = mediaAt(m_current);
    QStringList sorted = media();
    sortNaturally(sorted);
    replace(sorted);
    setCurrent(indexOf(playing));
}

int Playlist::nextRow(bool endedByItself)
{
    if (count() == 0)
        return -1;
    if (endedByItself && m_repeat == RepeatOne && m_current >= 0)
        return m_current;
    if (m_shuffle) {
        QList<int> waiting;
        for (int i = 0; i < count(); ++i) {
            if (!m_items.at(i).played)
                waiting.append(i);
        }
        if (waiting.isEmpty() && m_repeat == RepeatAll) {
            for (int i = 0; i < count(); ++i) {
                m_items[i].played = false;
                if (i != m_current || count() == 1)
                    waiting.append(i);
            }
        }
        return waiting.isEmpty() ? -1 : waiting.at(QRandomGenerator::global()->bounded(waiting.size()));
    }
    if (m_current + 1 < count())
        return m_current + 1;
    return m_repeat == RepeatAll ? 0 : -1;
}

int Playlist::previousRow() const
{
    if (count() == 0)
        return -1;
    if (m_current > 0)
        return m_current - 1;
    return m_repeat == RepeatAll ? count() - 1 : -1;
}

bool Playlist::isMediaFile(const QString &path)
{
    static const QSet<QString> suffixes{
        "3g2", "3gp", "asf", "avi", "divx", "f4v", "flv", "m2ts", "m2v", "m4v", "mkv", "mov", "mp4",
        "mpeg", "mpg", "mts", "mxf", "ogm", "ogv", "rm", "rmvb", "ts", "vob", "webm", "wmv", "y4m",
        "aac", "ac3", "aiff", "alac", "ape", "dts", "flac", "m4a", "m4b", "mka", "mp2", "mp3", "oga",
        "ogg", "opus", "wav", "wma", "wv"};
    return hasSuffix(path, suffixes);
}

bool Playlist::isSubtitleFile(const QString &path)
{
    static const QSet<QString> suffixes{"srt", "ass", "ssa", "vtt", "sub", "sup", "smi", "idx"};
    return hasSuffix(path, suffixes);
}

bool Playlist::isPlaylistFile(const QString &path)
{
    static const QSet<QString> suffixes{"m3u", "m3u8"};
    return hasSuffix(path, suffixes);
}

bool Playlist::isWebAddress(const QString &text)
{
    // An allowlist: mpv also understands schemes that read devices, run
    // helpers or build filter graphs, which no playlist or link should reach.
    const QUrl url(text.trimmed(), QUrl::StrictMode);
    return url.isValid() && !url.host().isEmpty()
        && (url.scheme() == u"http" || url.scheme() == u"https");
}

QString Playlist::titleFor(const QString &media)
{
    if (isWebAddress(media)) {
        const QUrl url(media);
        return url.fileName().isEmpty() ? url.host() : url.host() + u'/' + url.fileName();
    }
    return QFileInfo(media).fileName();
}

QStringList Playlist::folderMedia(const QString &folder)
{
    QStringList media;
    for (const QFileInfo &file : QDir(folder).entryInfoList(QDir::Files | QDir::Readable)) {
        if (isMediaFile(file.fileName()))
            media.append(file.absoluteFilePath());
    }
    sortNaturally(media);
    return media;
}

QStringList Playlist::readM3u(const QString &path)
{
    if (!QFileInfo(path).isFile())
        return {}; // Opening a pipe would wait forever.
    QFile file(path);
    // A playlist is a short text file; anything larger is not one.
    if (!file.open(QIODevice::ReadOnly) || file.size() > 8 * 1024 * 1024)
        return {};
    const QDir folder = QFileInfo(path).absoluteDir();
    constexpr int maximumEntries = 20000;
    QStringList media;
    for (const QString &raw : QString::fromUtf8(file.readAll()).split(u'\n')) {
        if (media.size() >= maximumEntries)
            break;
        const QString line = raw.trimmed();
        if (line.isEmpty() || line.startsWith(u'#'))
            continue;
        if (isWebAddress(line)) {
            media.append(line);
            continue;
        }
        const QUrl url(line);
        const QFileInfo target(folder, url.isLocalFile() ? url.toLocalFile() : line);
        if (target.isFile() && isMediaFile(target.fileName()))
            media.append(QDir::cleanPath(target.absoluteFilePath()));
    }
    return media;
}

bool Playlist::writeM3u(const QString &path, const QStringList &media)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write("#EXTM3U\n");
    for (const QString &item : media) {
        // The format has one entry per line, so such a name would become two.
        if (!item.contains(u'\n') && !item.contains(u'\r'))
            file.write(item.toUtf8() + '\n');
    }
    return file.commit();
}
