#ifndef KWINSCREENSHOT2BACKEND_H
#define KWINSCREENSHOT2BACKEND_H

#include "AScreenShotBackend.h"

#include <QByteArray>

#include <QDBusInterface>

class QDBusPendingCallWatcher;
class QSocketNotifier;


class KWinScreenShot2Backend : public AScreenShotBackend
{
    Q_OBJECT;
public:
    explicit KWinScreenShot2Backend(QObject *parent = nullptr);

    QStringView name() const noexcept override;

    ~KWinScreenShot2Backend() override;

public slots:
    void capture() override;

private slots:
    void onCallFinished(QDBusPendingCallWatcher *watcher);
    void onPipeReadyRead();

private:
    void reset();
    void finishWithFailure(const QString &reason);

    int m_pipeReadFd = -1;
    QSocketNotifier *m_notifier = nullptr;
    QByteArray m_buffer;
    int m_width = 0, m_height = 0, m_stride = 0, m_format = 0;
};

#endif // KWINSCREENSHOT2BACKEND_H
