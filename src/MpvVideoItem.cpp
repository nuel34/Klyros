#include "MpvVideoItem.h"

#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>

#include <mpv/client.h>
#include <mpv/render_gl.h>

class MpvRenderer : public QQuickFramebufferObject::Renderer
{
public:
    explicit MpvRenderer(mpv_handle *mpv)
        : m_mpv(mpv)
    {
        if (!m_mpv)
            return;

        mpv_opengl_init_params glParams{};
        glParams.get_proc_address = [](void *, const char *name) -> void * {
            auto *context = QOpenGLContext::currentContext();
            if (!context)
                return nullptr;
            auto procAddress = context->getProcAddress(name);
            return procAddress ? reinterpret_cast<void *>(procAddress) : nullptr;
        };

        mpv_render_param params[] = {
            {MPV_RENDER_PARAM_API_TYPE, const_cast<char *>(MPV_RENDER_API_TYPE_OPENGL)},
            {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &glParams},
            {MPV_RENDER_PARAM_INVALID, nullptr},
        };

        if (mpv_render_context_create(&m_context, m_mpv, params) < 0)
            m_context = nullptr;
    }

    ~MpvRenderer() override
    {
        if (m_context)
            mpv_render_context_free(m_context);
    }

    void render() override
    {
        if (!m_context)
            return;

        auto *fbo = framebufferObject();
        if (!fbo)
            return;
        mpv_opengl_fbo glFbo{
            static_cast<int>(fbo->handle()),
            fbo->width(),
            fbo->height(),
            0,
        };
        int flipY = 1;
        mpv_render_param params[] = {
            {MPV_RENDER_PARAM_OPENGL_FBO, &glFbo},
            {MPV_RENDER_PARAM_FLIP_Y, &flipY},
            {MPV_RENDER_PARAM_INVALID, nullptr},
        };
        mpv_render_context_render(m_context, params);
        update();
    }

private:
    mpv_handle *m_mpv = nullptr;
    mpv_render_context *m_context = nullptr;
};

MpvVideoItem::MpvVideoItem(QQuickItem *parent)
    : QQuickFramebufferObject(parent)
{
    setTextureFollowsItemSize(true);
}

QQuickFramebufferObject::Renderer *MpvVideoItem::createRenderer() const
{
    return new MpvRenderer(m_controller ? m_controller->mpvHandle() : nullptr);
}

PlaybackController *MpvVideoItem::controller() const
{
    return m_controller;
}

void MpvVideoItem::setController(PlaybackController *controller)
{
    if (m_controller == controller)
        return;

    if (m_controller)
        disconnect(m_controller, &QObject::destroyed, this, nullptr);

    m_controller = controller;
    if (m_controller) {
        connect(m_controller, &QObject::destroyed, this, [this, controller](QObject *) {
            if (m_controller == controller) {
                m_controller = nullptr;
                emit controllerChanged();
                update();
            }
        });
    }
    emit controllerChanged();
    update();
}
