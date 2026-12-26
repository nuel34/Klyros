#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// The desktop's own file dialog, through xdg-desktop-portal.
class FilePicker : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")

public:
    enum Purpose { OpenMedia, OpenFolder, AddMedia, AddSubtitle, SavePlaylist };
    Q_ENUM(Purpose)

    using QObject::QObject;

    Q_INVOKABLE void show(Purpose purpose);

signals:
    void chosen(FilePicker::Purpose purpose, const QStringList &paths);
    void failed(const QString &message);

private slots:
    void handleResponse(uint response, const QVariantMap &results);

private:
    void finish();

    Purpose m_purpose = OpenMedia;
    QString m_request;
};
