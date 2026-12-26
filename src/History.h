#pragma once

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

// Where each file was left, and its bookmarks. Kept in one private JSON file.
class History
{
public:
    explicit History(const QString &file);

    void setPosition(const QString &media, double position, double duration);
    // Where to resume, or 0 when the file was barely started or finished.
    double resumePosition(const QString &media) const;
    QList<double> bookmarks(const QString &media) const;
    // Adds a bookmark, or removes the one already within a second of it.
    bool toggleBookmark(const QString &media, double position);
    QStringList recent(int limit) const;
    void clear();
    bool save() const;

private:
    struct Entry {
        double position = 0;
        double duration = 0;
        qint64 seen = 0;
        QList<double> bookmarks;
    };
    QString m_file;
    QHash<QString, Entry> m_entries;
};
