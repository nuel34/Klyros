#include "MpvVideoItem.h"

#include <QGuiApplication>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QQuickWindow>
#include <QtGui/qguiapplication_platform.h>

#include <mpv/client.h>
#include <mpv/render_gl.h>

class MpvRenderer : public QQuickFramebufferObject::Renderer
{
public:
    explicit MpvRenderer(PlaybackController *controller)
    {
        if (!controller || !controller->mpvHandle())
            return;

        mpv_opengl_init_params glParams{};
        glParams.get_proc_address = [](void *, const char *name) -> void * {
            auto *context = QOpenGLContext::currentContext();
            return context ? reinterpret_cast<void *>(context->getProcAddress(name)) : nullptr;
        };

        // The display connection is what lets decoded frames stay on the GPU.
        mpv_render_param display{MPV_RENDER_PARAM_INVALID, nullptr};
#if QT_CONFIG(wayland)
        if (auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>())
            display = {MPV_RENDER_PARAM_WL_DISPLAY, wayland->display()};
#endif
#if QT_CONFIG(xcb)
        if (auto *x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>())
            display = {MPV_RENDER_PARAM_X11_DISPLAY, x11->display()};
#endif
        mpv_render_param params[] = {
            {MPV_RENDER_PARAM_API_TYPE, const_cast<char *>(MPV_RENDER_API_TYPE_OPENGL)},
            {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &glParams},
            display,
            {MPV_RENDER_PARAM_INVALID, nullptr},
        };
        if (mpv_render_context_create(&m_context, controller->mpvHandle(), params) < 0) {
            qWarning("Could not create the mpv video renderer");
            m_context = nullptr;
            return;
        }
        // The controller outlives every renderer, unlike the item.
        mpv_render_context_set_update_callback(m_context, [](void *data) {
            emit static_cast<PlaybackController *>(data)->frameReady();
        }, controller);
    }

    ~MpvRenderer() override
    {
        if (m_context) {
            mpv_render_context_set_update_callback(m_context, nullptr, nullptr);
            mpv_render_context_free(m_context);
        }
    }

    void render() override
    {
        auto *fbo = framebufferObject();
        if (!m_context || !fbo)
            return;
        mpv_render_context_update(m_context);
        mpv_opengl_fbo target{static_cast<int>(fbo->handle()), fbo->width(), fbo->height(), 0};
        int flipY = 0;
        int block = 0; // Qt paces frames; waiting here would stall the interface.
        mpv_render_param params[] = {
            {MPV_RENDER_PARAM_OPENGL_FBO, &target},
            {MPV_RENDER_PARAM_FLIP_Y, &flipY},
            {MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME, &block},
            {MPV_RENDER_PARAM_INVALID, nullptr},
        };
        mpv_render_context_render(m_context, params);
    }

private:
    mpv_render_context *m_context = nullptr;
};

MpvVideoItem::MpvVideoItem(QQuickItem *parent)
    : QQuickFramebufferObject(parent)
{
    setTextureFollowsItemSize(true);
}

QQuickFramebufferObject::Renderer *MpvVideoItem::createRenderer() const
{
    auto *renderer = new MpvRenderer(m_controller);
    // Even if it failed, there is nothing more to wait for: sound still plays.
    // This runs on the render thread.
    if (m_controller)
        QMetaObject::invokeMethod(m_controller, &PlaybackController::rendererReady, Qt::QueuedConnection);
    return renderer;
}

void MpvVideoItem::itemChange(ItemChange change, const ItemChangeData &value)
{
    // Without OpenGL Qt never asks for a renderer, so none will ever be ready.
    if (change == ItemSceneChange && value.window) {
        QQuickWindow *window = value.window;
        connect(window, &QQuickWindow::sceneGraphInitialized, this, [this, window] {
            if (m_controller && window->rendererInterface()->graphicsApi() != QSGRendererInterface::OpenGL) {
                qInfo("No OpenGL here, so there will be sound but no picture");
                m_controller->rendererReady();
            }
        }, Qt::QueuedConnection);
    }
    QQuickFramebufferObject::itemChange(change, value);
}

void MpvVideoItem::setController(PlaybackController *controller)
{
    if (m_controller == controller)
        return;
    if (m_controller)
        m_controller->disconnect(this);
    m_controller = controller;
    // Drawn only when mpv has something new, so a paused video costs nothing.
    if (m_controller) {
        connect(m_controller, &PlaybackController::frameReady, this, &QQuickItem::update, Qt::QueuedConnection);
        m_controller->expectRenderer();
    }
    emit controllerChanged();
    update();
}
