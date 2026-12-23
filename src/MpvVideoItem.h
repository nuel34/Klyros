#pragma once

#include "PlaybackController.h"

#include <QQuickFramebufferObject>

class MpvVideoItem : public QQuickFramebufferObject
{
    Q_OBJECT
    Q_PROPERTY(PlaybackController *controller READ controller WRITE setController NOTIFY controllerChanged)

public:
    explicit MpvVideoItem(QQuickItem *parent = nullptr);
    Renderer *createRenderer() const override;

    PlaybackController *controller() const;
    void setController(PlaybackController *controller);

signals:
    void controllerChanged();

private:
    PlaybackController *m_controller = nullptr;
};
