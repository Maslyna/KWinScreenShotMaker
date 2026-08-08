#ifndef QTSCREENCAPTUREBACKEND_H
#define QTSCREENCAPTUREBACKEND_H

#include "AScreenShotBackend.h"

#include <QMediaCaptureSession>
#include <QScreenCapture>
#include <QVideoSink>


class QtScreenCaptureBackend : public AScreenShotBackend
{
    Q_OBJECT
public:
    explicit QtScreenCaptureBackend(QScreen *screen = nullptr, QObject *parent = nullptr);
    ~QtScreenCaptureBackend() override = default;

    QStringView name() const noexcept override;

public slots:
    void capture() override;

private slots:
    void onVideoFrameChanged(const QVideoFrame &frame);

private:
    QMediaCaptureSession m_session;
    QScreenCapture m_screenCapture;
    QVideoSink m_sink;
};


#endif // QTSCREENCAPTUREBACKEND_H
