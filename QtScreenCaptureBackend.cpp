#include "QtScreenCaptureBackend.h"

#include <QGuiApplication>
#include <QImage>
#include <QScreen>
#include <QVideoFrame>
#include <QVideoFrameFormat>

#include <QString>
#include <QStringView>

using namespace Qt::Literals::StringLiterals;


QtScreenCaptureBackend::QtScreenCaptureBackend(QScreen *screen, QObject *parent)
    : AScreenShotBackend(parent)
{
    m_session.setScreenCapture(&m_screenCapture);
    m_session.setVideoSink(&m_sink);
    m_screenCapture.setScreen(screen ? screen : QGuiApplication::primaryScreen());

    connect(&m_sink, &QVideoSink::videoFrameChanged,
            this, &QtScreenCaptureBackend::onVideoFrameChanged);
}

QStringView QtScreenCaptureBackend::name() const noexcept
{
    return u"QtScreenCaptureBackend"_sv;
}

void QtScreenCaptureBackend::capture()
{
    m_screenCapture.start();
}

void QtScreenCaptureBackend::onVideoFrameChanged(const QVideoFrame &frame)
{
    m_screenCapture.stop(); // one-shot per capture() call

    QVideoFrame f(frame);
    if (!f.map(QVideoFrame::ReadOnly)) {
        emit captureFailed(QStringLiteral("failed to map video frame"));
        return;
    }

    QImage img(f.bits(0), f.width(), f.height(), f.bytesPerLine(0),
               QVideoFrameFormat::imageFormatFromPixelFormat(f.pixelFormat()));

    // must deep-copy: f.bits(0) is only valid while mapped, and we're
    // handing the image off asynchronously via signal, not saving it inline
    QImage result = img.copy();
    f.unmap();

    emit captured(result);
}