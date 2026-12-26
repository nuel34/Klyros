#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QString>
#include <QtQml/qqmlregistration.h>

class Playlist : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int current READ current NOTIFY currentChanged)
    Q_PROPERTY(Repeat repeat READ repeat WRITE setRepeat NOTIFY modeChanged)
    Q_PROPERTY(bool shuffle READ shuffle WRITE setShuffle NOTIFY modeChanged)

public:
    enum Role { MediaRole = Qt::UserRole + 1, TitleRole, CurrentRole };
    enum Repeat { RepeatOff, RepeatAll, RepeatOne };
    Q_ENUM(Repeat)

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return static_cast<int>(m_items.size()); }
    int current() const { return m_current; }
    Repeat repeat() const { return m_repeat; }
    bool shuffle() const { return m_shuffle; }
    void setRepeat(Repeat repeat);
    void setShuffle(bool shuffle);
    void setCurrent(int row);

    QString mediaAt(int row) const;
    QStringList media() const;
    int indexOf(const QString &media) const;
    void append(const QStringList &media);
    void replace(const QStringList &media);

    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void move(int from, int to);
    Q_INVOKABLE void clear();
    Q_INVOKABLE void sort();

    // The row to play next, or -1. Repeat One applies only when an item ends by
    // itself; pressing Next still moves on.
    int nextRow(bool endedByItself);
    int previousRow() const;

    static bool isMediaFile(const QString &path);
    static bool isSubtitleFile(const QString &path);
    static bool isPlaylistFile(const QString &path);
    static bool isWebAddress(const QString &text);
    static QString titleFor(const QString &media);
    // Every media file in a folder, in natural order (2 before 10).
    static QStringList folderMedia(const QString &folder);
    static QStringList readM3u(const QString &path);
    static bool writeM3u(const QString &path, const QStringList &media);

signals:
    void countChanged();
    void currentChanged();
    void modeChanged();

private:
    struct Item {
        QString media;
        bool played = false;
    };
    QList<Item> m_items;
    int m_current = -1;
    Repeat m_repeat = RepeatOff;
    bool m_shuffle = false;
};
