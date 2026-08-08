#ifndef ASCREENSHOTBACKEND_H
#define ASCREENSHOTBACKEND_H

#include <QObject>

class QImage;
class QStringView;

class AScreenShotBackend : public QObject {
    Q_OBJECT
public:
    explicit AScreenShotBackend(QObject *parent = nullptr) : QObject(parent) {}
    ~AScreenShotBackend() override = default;

    virtual QStringView name() const noexcept = 0;

public slots:
    virtual void capture() = 0;

signals:
    void captured(const QImage &image);
    void captureFailed(const QString &reason);
};
#endif // ASCREENSHOTBACKEND_H
