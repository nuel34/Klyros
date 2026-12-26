#include "History.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include <algorithm>

namespace {
constexpr int maximumEntries = 500;
}

History::History(const QString &path)
    : m_file(path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject entries = QJsonDocument::fromJson(file.readAll()).object();
    for (auto it = entries.begin(); it != entries.end(); ++it) {
        const QJsonObject object = it.value().toObject();
        Entry entry;
        entry.position = object.value(u"position").toDouble();
        entry.duration = object.value(u"duration").toDouble();
        entry.seen = object.value(u"seen").toInteger();
        for (const QJsonValue &mark : object.value(u"bookmarks").toArray())
            entry.bookmarks.append(mark.toDouble());
        m_entries.insert(it.key(), entry);
    }
}

void History::setPosition(const QString &media, double position, double duration)
{
    Entry &entry = m_entries[media];
    entry.position = position;
    entry.duration = duration;
    entry.seen = QDateTime::currentMSecsSinceEpoch();
    if (m_entries.size() > maximumEntries) {
        const auto oldest = std::min_element(m_entries.begin(), m_entries.end(),
                                             [](const Entry &a, const Entry &b) { return a.seen < b.seen; });
        m_entries.erase(oldest);
    }
}

double History::resumePosition(const QString &media) const
{
    const Entry entry = m_entries.value(media);
    if (entry.position < 5 || entry.duration <= 0 || entry.position > entry.duration * 0.95)
        return 0;
    return entry.position;
}

QList<double> History::bookmarks(const QString &media) const
{
    return m_entries.value(media).bookmarks;
}

bool History::toggleBookmark(const QString &media, double position)
{
    Entry &entry = m_entries[media];
    if (entry.seen == 0)
        entry.seen = QDateTime::currentMSecsSinceEpoch();
    const auto near = std::find_if(entry.bookmarks.begin(), entry.bookmarks.end(),
                                   [position](double mark) { return qAbs(mark - position) < 1.0; });
    if (near != entry.bookmarks.end()) {
        entry.bookmarks.erase(near);
        return false;
    }
    entry.bookmarks.append(position);
    std::sort(entry.bookmarks.begin(), entry.bookmarks.end());
    return true;
}

QStringList History::recent(int limit) const
{
    QStringList media = m_entries.keys();
    std::sort(media.begin(), media.end(), [this](const QString &a, const QString &b) {
        return m_entries.value(a).seen > m_entries.value(b).seen;
    });
    return media.mid(0, limit);
}

void History::clear()
{
    m_entries.clear();
}

bool History::save() const
{
    QJsonObject entries;
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        QJsonArray bookmarks;
        for (double mark : it->bookmarks)
            bookmarks.append(mark);
        entries.insert(it.key(), QJsonObject{{"position", it->position}, {"duration", it->duration},
                                             {"seen", it->seen}, {"bookmarks", bookmarks}});
    }
    if (!QDir().mkpath(QFileInfo(m_file).path()))
        return false;
    QSaveFile file(m_file);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    // What someone watches is private to them.
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    file.write(QJsonDocument(entries).toJson(QJsonDocument::Compact));
    return file.commit();
}
