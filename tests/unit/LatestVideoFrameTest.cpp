#include "media/LatestVideoFrame.h"

#include <QImage>
#include <QTest>
#include <atomic>
#include <thread>

class LatestVideoFrameTest : public QObject {
    Q_OBJECT
  private slots:
    void latestAndClose() {
        LatestVideoFrame queue;
        QVERIFY(!queue.push(QVideoFrame()));
        QImage red(16, 16, QImage::Format_RGBA8888);
        red.fill(Qt::red);
        QImage blue(16, 16, QImage::Format_RGBA8888);
        blue.fill(Qt::blue);
        QVERIFY(queue.push(QVideoFrame(red)));
        QVERIFY(queue.push(QVideoFrame(blue)));
        auto frame = queue.take();
        QVERIFY(frame.has_value());
        QCOMPARE(frame->toImage().pixelColor(0, 0), QColor(Qt::blue));
        QVERIFY(!queue.take());
        QVERIFY(queue.push(QVideoFrame(red)));
        queue.close();
        QVERIFY(!queue.take());
        QVERIFY(!queue.push(QVideoFrame(red)));
        queue.close();
    }

    void concurrentClose() {
        LatestVideoFrame queue;
        QImage image(16, 16, QImage::Format_RGBA8888);
        image.fill(Qt::black);
        std::atomic_bool started{false};
        std::thread producer([&] {
            started = true;
            for (int i = 0; i < 10000; ++i)
                if (!queue.push(QVideoFrame(image)))
                    break;
        });
        while (!started)
            std::this_thread::yield();
        queue.close();
        producer.join();
        QVERIFY(!queue.take());
        QVERIFY(!queue.push(QVideoFrame(image)));
    }
};

QTEST_GUILESS_MAIN(LatestVideoFrameTest)
#include "LatestVideoFrameTest.moc"
