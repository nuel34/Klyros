#pragma once

#include "PlaybackController.h"

#include <QPointer>
#include <QQuickFramebufferObject>

class MpvVideoItem : public QQuickFramebufferObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(PlaybackController *controller READ controller WRITE setController NOTIFY controllerChanged)

public:
    explicit MpvVideoItem(QQuickItem *parent = nullptr);
    Renderer *createRenderer() const override;

    PlaybackController *controller() const { return m_controller; }
    void setController(PlaybackController *controller);

protected:
    void itemChange(ItemChange change, const ItemChangeData &value) override;

signals:
    void controllerChanged();

private:
    QPointer<PlaybackController> m_controller;
};
