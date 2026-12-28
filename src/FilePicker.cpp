#include "FilePicker.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QRandomGenerator>
#include <QUrl>

namespace {
const QString service = QStringLiteral("org.freedesktop.portal.Desktop");
const QString requestInterface = QStringLiteral("org.freedesktop.portal.Request");
}

void FilePicker::show(Purpose purpose)
{
    if (!m_request.isEmpty())
        return; // The dialog is already open.

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        emit failed(tr("The desktop's file dialog is not available"));
        return;
    }
    m_purpose = purpose;

    // The answer's address is worked out first and listened to before asking,
    // so a fast answer cannot be missed.
    const QString token = QStringLiteral("playfern%1").arg(QRandomGenerator::global()->generate());
    const QString sender = bus.baseService().mid(1).replace(u'.', u'_');
    m_request = QStringLiteral("/org/freedesktop/portal/desktop/request/%1/%2").arg(sender, token);
    bus.connect(service, m_request, requestInterface, QStringLiteral("Response"),
                this, SLOT(handleResponse(uint, QVariantMap)));

    QVariantMap options{{"handle_token", token}};
    QString title;
    QString method = QStringLiteral("OpenFile");
    switch (purpose) {
    case OpenMedia:
        title = tr("Open");
        options.insert(QStringLiteral("multiple"), true);
        break;
    case OpenFolder:
        title = tr("Open Folder");
        options.insert(QStringLiteral("directory"), true);
        break;
    case AddMedia:
        title = tr("Add to Playlist");
        options.insert(QStringLiteral("multiple"), true);
        break;
    case AddSubtitle:
        title = tr("Add Subtitles");
        break;
    case SavePlaylist:
        title = tr("Save Playlist");
        method = QStringLiteral("SaveFile");
        options.insert(QStringLiteral("current_name"), QStringLiteral("playlist.m3u8"));
        break;
    }

    QDBusMessage call = QDBusMessage::createMethodCall(service, QStringLiteral("/org/freedesktop/portal/desktop"),
                                                       QStringLiteral("org.freedesktop.portal.FileChooser"), method);
    call << QString() << title << options;
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *done) {
        const QDBusPendingReply<QDBusObjectPath> reply = *done;
        done->deleteLater();
        if (reply.isError()) {
            finish();
            emit failed(tr("The desktop's file dialog is not available"));
        }
    });
}

void FilePicker::handleResponse(uint response, const QVariantMap &results)
{
    const Purpose purpose = m_purpose;
    finish();
    if (response != 0)
        return;
    QStringList paths;
    for (const QString &uri : results.value(QStringLiteral("uris")).toStringList()) {
        const QUrl url(uri);
        if (url.isLocalFile())
            paths.append(url.toLocalFile());
    }
    if (!paths.isEmpty())
        emit chosen(purpose, paths);
}

void FilePicker::finish()
{
    QDBusConnection::sessionBus().disconnect(service, m_request, requestInterface, QStringLiteral("Response"),
                                             this, SLOT(handleResponse(uint, QVariantMap)));
    m_request.clear();
}
