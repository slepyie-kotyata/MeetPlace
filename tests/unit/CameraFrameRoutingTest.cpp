#include "media/LocalCameraManager.h"

#include <QImage>
#include <QSignalSpy>
#include <QTest>

class CameraFrameRoutingTest : public QObject {
    Q_OBJECT
  private slots:
    void routesWithoutDevice() {
        LocalCameraManager manager;
        auto *capture = manager.findChild<QVideoSink *>();
        QVERIFY(capture);
        QVideoSink preview;
        manager.setVideoSink(&preview);
        QCOMPARE(manager.videoSink(), &preview);
        QSignalSpy frames(&manager, &LocalCameraManager::videoFrameAvailable);
        QSignalSpy dimensions(&manager, &LocalCameraManager::frameArrived);
        QImage image(16, 16, QImage::Format_RGBA8888);
        image.fill(Qt::red);
        capture->setVideoFrame(QVideoFrame(image));
        QCOMPARE(frames.size(), 1);
        QCOMPARE(dimensions.size(), 1);
        QVERIFY(preview.videoFrame().isValid());
        QCOMPARE(preview.videoFrame().toImage().pixelColor(0, 0), QColor(Qt::red));
        manager.setVideoSink(nullptr);
        capture->setVideoFrame(QVideoFrame());
        capture->setVideoFrame(QVideoFrame(image));
        QCOMPARE(frames.size(), 2);
    }

    void previewDestruction() {
        LocalCameraManager manager;
        QSignalSpy changes(&manager, &LocalCameraManager::videoSinkChanged);
        auto preview = std::make_unique<QVideoSink>();
        manager.setVideoSink(preview.get());
        preview.reset();
        QCOMPARE(manager.videoSink(), nullptr);
        QCOMPARE(changes.size(), 2);
    }
};

QTEST_GUILESS_MAIN(CameraFrameRoutingTest)
#include "CameraFrameRoutingTest.moc"
