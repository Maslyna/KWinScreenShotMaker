#include "KWinScreenShot2Backend.h"

#include <QStringView>
#include <QString>


#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusUnixFileDescriptor>
#include <QImage>
#include <QSocketNotifier>

#include <cerrno>
#include <fcntl.h>
#include <unistd.h>


using namespace Qt::Literals::StringLiterals;

namespace {

const QString g_screenshot_service = u"org.kde.KWin.ScreenShot2"_s;
const QString g_screenshot_object_path = u"/org/kde/KWin/ScreenShot2"_s;
const QString g_screen_shot_interface = u"org.kde.KWin.ScreenShot2"_s;

}
KWinScreenShot2Backend::KWinScreenShot2Backend(QObject *parent)
    : AScreenShotBackend(parent)
{
}

KWinScreenShot2Backend::~KWinScreenShot2Backend()
{
    reset();
}

QStringView KWinScreenShot2Backend::name() const noexcept
{
    return u"KWinScreenShot2";
}

void KWinScreenShot2Backend::capture()
{
    reset();

    int fds[2];
    if (pipe2(fds, O_CLOEXEC) == -1) {
        finishWithFailure(QStringLiteral("failed to create pipe"));
        return;
    }
    m_pipeReadFd = fds[0];
    const int writeFd = fds[1];

    QVariantMap options;
    options.insert(QStringLiteral("include-cursor"), false);
    options.insert(QStringLiteral("native-resolution"), true);

    QDBusMessage message = QDBusMessage::createMethodCall(
        g_screenshot_service, g_screenshot_object_path,
        g_screen_shot_interface, QStringLiteral("CaptureActiveScreen"));
    message << QVariant(options) << QVariant::fromValue(QDBusUnixFileDescriptor(writeFd));

    // QDBusUnixFileDescriptor dup()s writeFd when it's marshalled; close our copy.
    ::close(writeFd);

    QDBusPendingCall call = QDBusConnection::sessionBus().asyncCall(message);
    auto *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished,
            this, &KWinScreenShot2Backend::onCallFinished);
}

void KWinScreenShot2Backend::onCallFinished(QDBusPendingCallWatcher *watcher)
{
    watcher->deleteLater();
    QDBusPendingReply<QVariantMap> reply = *watcher;

    if (reply.isError()) {
        ::close(m_pipeReadFd);
        m_pipeReadFd = -1;
        finishWithFailure(reply.error().message());
        return;
    }

    const QVariantMap metadata = reply.value();
    if (metadata.value(QStringLiteral("type")).toString() != QLatin1String("raw")) {
        finishWithFailure(QStringLiteral("unexpected screenshot payload type"));
        return;
    }

    m_width = metadata.value(QStringLiteral("width")).toUInt();
    m_height = metadata.value(QStringLiteral("height")).toUInt();
    m_stride = metadata.value(QStringLiteral("stride")).toUInt();
    m_format = metadata.value(QStringLiteral("format")).toUInt();

    fcntl(m_pipeReadFd, F_SETFL, fcntl(m_pipeReadFd, F_GETFL, 0) | O_NONBLOCK);
    m_notifier = new QSocketNotifier(m_pipeReadFd, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated,
            this, &KWinScreenShot2Backend::onPipeReadyRead);
}

void KWinScreenShot2Backend::onPipeReadyRead()
{
    char chunk[65536] = {};
    while (true) {
        const qint64 n = ::read(m_pipeReadFd, chunk, sizeof(chunk));
        if (n > 0) { m_buffer.append(chunk, n); continue; }
        if (n == 0) break; // EOF: KWin's writer closed the fd, frame is complete
        if (errno == EAGAIN || errno == EWOULDBLOCK) return; // wait for next activation
        finishWithFailure(QStringLiteral("error reading screenshot pipe"));
        return;
    }

    const auto expected = static_cast<qsizetype>(m_stride) * m_height;
    if (m_buffer.size() < expected) {
        finishWithFailure(QStringLiteral("incomplete screenshot data"));
        return;
    }

    QImage image(reinterpret_cast<const uchar *>(m_buffer.constData()),
                 m_width, m_height, m_stride, static_cast<QImage::Format>(m_format));
    QImage result = image.copy(); // detach before m_buffer is freed

    reset();
    emit captured(result);
}

void KWinScreenShot2Backend::finishWithFailure(const QString &reason)
{
    reset();
    emit captureFailed(reason);
}

void KWinScreenShot2Backend::reset()
{
    delete m_notifier;
    m_notifier = nullptr;
    if (m_pipeReadFd != -1) { ::close(m_pipeReadFd); m_pipeReadFd = -1; }
    m_buffer.clear();
    m_width = m_height = m_stride = m_format = 0;
}