#include "AudioManager.h"

#include <QMediaDevices>
#include <QMediaFormat>
#include <QPermissions>
#include <QSettings>

#include <QGuiApplication>

#include <algorithm>
#include <cmath>

namespace {
QAudioDevice findDevice(const QList<QAudioDevice> &devices, const QString &id) {
    for (const auto &device : devices)
        if (QString::fromUtf8(device.id()) == id)
            return device;
    return {};
}
} // namespace

AudioManager::AudioManager(QObject *parent)
    : QObject(parent), m_devices(new QMediaDevices(this)), m_timer(new QTimer(this)) {
    const float threshold = QSettings().value(QStringLiteral("audio/inputThreshold"), 0.0).toFloat();
    if (std::isfinite(threshold))
        m_inputThreshold = std::clamp(threshold, 0.0f, 1.0f);
    refreshDeviceLists();
    connect(m_devices, &QMediaDevices::audioInputsChanged, this, &AudioManager::handleInputsChanged);
    connect(m_devices, &QMediaDevices::audioOutputsChanged, this, [this] {
        m_outputDevice = findDevice(m_devices->audioOutputs(), selectedOutputId());
        refreshDeviceLists();
        emit selectedOutputChanged();
    });

    m_timer->setInterval(30);
    connect(m_timer, &QTimer::timeout, this, [this] {
        if (!m_io)
            return;

        const auto *source = m_source;
        alignas(float) char buf[4096];
        for (int chunks = 0; chunks < 16 && m_io && m_source == source; ++chunks) {
            const qsizetype n = m_io->read(buf, sizeof(buf));
            if (n <= 0)
                break;
            const auto format = source->format();
            processSamples(buf, n);
            if (m_source == source)
                emit pcmAvailable(QByteArray(buf, n), format);
        }
    });
}

void AudioManager::setInputThreshold(float threshold) {
    if (!std::isfinite(threshold))
        return;
    threshold = std::clamp(threshold, 0.0f, 1.0f);
    if (m_inputThreshold == threshold)
        return;
    m_inputThreshold = threshold;
    QSettings().setValue(QStringLiteral("audio/inputThreshold"), threshold);
    emit inputThresholdChanged();
}

void AudioManager::selectInput(const QString &deviceId) {
    m_inputDevice = findDevice(m_devices->audioInputs(), deviceId);
    if (m_inputDevice.isNull())
        m_inputDevice = QMediaDevices::defaultAudioInput();
    emit selectedInputChanged();
    closeInput();
    updateCapture();
    qDebug() << "Input device:" << m_inputDevice.description();
}

void AudioManager::selectOutput(const QString &deviceId) {
    m_outputDevice = findDevice(m_devices->audioOutputs(), deviceId);
    emit selectedOutputChanged();
    qDebug() << "Output device:" << m_outputDevice.description()
             << "preferred:" << m_outputDevice.preferredFormat().sampleRate() << "Hz";
}

void AudioManager::startMeter() {
    m_meterRequested = true;
    updateCapture();
}

Qt::PermissionStatus AudioManager::ensureMicPermission(const std::function<void()> &onGrantedAsync) {
    QMicrophonePermission micPermission;
    switch (qGuiApp->checkPermission(micPermission)) {
    case Qt::PermissionStatus::Undetermined:
        qGuiApp->requestPermission(micPermission, this, [this, onGrantedAsync] { onGrantedAsync(); });
        return Qt::PermissionStatus::Undetermined;
    case Qt::PermissionStatus::Denied:
        qWarning() << "Microphone permission denied";
        emit mediaErrorOccurred(QStringLiteral("permission-denied"),
                                QStringLiteral("Нет доступа к микрофону (System Settings → Privacy → Microphone)"));
        return Qt::PermissionStatus::Denied;
    case Qt::PermissionStatus::Granted:
        break;
    }
    return Qt::PermissionStatus::Granted;
}

// микрофон один на звонок и настройки
void AudioManager::updateCapture() {
    if (!m_meterRequested && !m_callRequested) {
        closeInput();
        return;
    }
    if (!m_source && !m_permissionPending) {
        const auto permission = ensureMicPermission([this] {
            m_permissionPending = false;
            updateCapture();
        });
        m_permissionPending = permission == Qt::PermissionStatus::Undetermined;
        if (permission == Qt::PermissionStatus::Denied ||
            (permission == Qt::PermissionStatus::Granted && !openInput())) {
            m_meterRequested = false;
            m_callRequested = false;
        }
    }
    updateCaptureState();
}

void AudioManager::updateCaptureState() {
    const bool metering = m_source && m_meterRequested;
    if (m_metering != metering) {
        m_metering = metering;
        emit meteringChanged();
    }
    const bool callCapturing = m_source && m_callRequested;
    if (m_callCapturing != callCapturing) {
        m_callCapturing = callCapturing;
        emit micStateChanged(callCapturing);
    }
}

bool AudioManager::openInput() {
    if (m_inputDevice.isNull()) {
        m_inputDevice = QMediaDevices::defaultAudioInput();
        emit selectedInputChanged();
    }

    const QAudioFormat fmt = m_inputDevice.preferredFormat();
    if (!fmt.isValid()) {
        emit mediaErrorOccurred(QStringLiteral("open-failed"), QStringLiteral("Микрофон не найден"));
        return false;
    }
    qDebug() << "Mic start:" << m_inputDevice.description() << fmt.sampleRate() << "Hz," << fmt.channelCount() << "ch,"
             << "fmt:" << fmt.sampleFormat();

    m_source = new QAudioSource(m_inputDevice, fmt, this);
    m_source->setVolume(m_inputVolume);
    m_io = m_source->start();
    if (!m_io || m_source->error() != QAudio::NoError) {
        qWarning() << "Failed to start audio input";
        m_source->deleteLater();
        m_source = nullptr;
        m_io = nullptr;
        emit mediaErrorOccurred(QStringLiteral("open-failed"),
                                QStringLiteral("Не удалось открыть микрофон: %1").arg(m_inputDevice.description()));
        return false;
    }
    m_timer->start();
    return true;
}

void AudioManager::closeInput() {
    if (!m_source) {
        updateCaptureState();
        return;
    }
    m_timer->stop();
    m_source->stop();
    m_io = nullptr;
    m_source->deleteLater();
    m_source = nullptr;
    if (m_level != 0.0f) {
        m_level = 0.0f;
        emit inputLevelChanged(m_level);
    }
    emit captureStopped();
    updateCaptureState();
}

void AudioManager::onMicToggleRequested(bool enable) {
    m_callRequested = enable;
    updateCapture();
}

void AudioManager::handleInputsChanged() {
    refreshDeviceLists();

    if (!m_source)
        return;
    const QByteArray activeId = m_inputDevice.id();
    const auto inputs = m_devices->audioInputs();
    const bool lost =
        std::none_of(inputs.cbegin(), inputs.cend(), [&activeId](const QAudioDevice &d) { return d.id() == activeId; });
    if (lost) {
        qWarning() << "Audio input lost:" << m_inputDevice.description();
        closeInput();
        m_inputDevice = {};
        emit selectedInputChanged();
        emit mediaErrorOccurred(QStringLiteral("device-lost"), QStringLiteral("Микрофон отключён"));
        updateCapture();
    }
}

void AudioManager::processSamples(const void *data, qsizetype bytes) {
    const QAudioFormat::SampleFormat sf = m_source->format().sampleFormat();
    double sum = 0.0;
    qsizetype count = 0;

    if (sf == QAudioFormat::Int16) {
        const auto *s = static_cast<const qint16 *>(data);
        count = bytes / 2;
        for (qsizetype i = 0; i < count; ++i) {
            const double v = s[i] / 32768.0;
            sum += v * v;
        }
    } else if (sf == QAudioFormat::Float) {
        const auto *s = static_cast<const float *>(data);
        count = bytes / 4;
        for (qsizetype i = 0; i < count; ++i)
            sum += double(s[i]) * double(s[i]);
    } else if (sf == QAudioFormat::Int32) {
        const auto *s = static_cast<const qint32 *>(data);
        count = bytes / 4;
        for (qsizetype i = 0; i < count; ++i) {
            const double v = s[i] / 2147483648.0;
            sum += v * v;
        }
    } else if (sf == QAudioFormat::UInt8) {
        const auto *s = static_cast<const quint8 *>(data);
        count = bytes;
        for (qsizetype i = 0; i < count; ++i) {
            const double v = (s[i] - 128.0) / 128.0;
            sum += v * v;
        }
    } else {
        return;
    }

    if (count == 0)
        return;
    m_level = float(qBound(0.0, std::sqrt(sum / count), 1.0));
    emit inputLevelChanged(m_level);
}

void AudioManager::stopMeter() {
    m_meterRequested = false;
    updateCapture();
}

AudioManager::~AudioManager() {
    m_callRequested = false;
    stopMeter();
}

QAudioDevice AudioManager::outputDevice() const {
    return m_outputDevice.isNull() ? QMediaDevices::defaultAudioOutput() : m_outputDevice;
}

float AudioManager::outputVolume() const {
    return m_outputVolume;
}

void AudioManager::setOutputVolume(float volume) {
    if (!std::isfinite(volume))
        return;
    volume = qBound(0.0f, volume, 1.0f);
    if (qFuzzyCompare(m_outputVolume, volume))
        return;
    m_outputVolume = volume;
    emit outputVolumeChanged();
}

QVariantList AudioManager::audioInputs() const {
    return m_inputs;
}
QVariantList AudioManager::audioOutputs() const {
    return m_outputs;
}

QString AudioManager::selectedInputId() const {
    return QString::fromUtf8(m_inputDevice.id());
}

QString AudioManager::selectedOutputId() const {
    return QString::fromUtf8(m_outputDevice.id());
}

bool AudioManager::metering() const {
    return m_metering;
}
float AudioManager::inputLevel() const {
    return m_level;
}

float AudioManager::inputVolume() const {
    return m_inputVolume;
}

void AudioManager::setInputVolume(float volume) {
    if (!std::isfinite(volume))
        return;
    volume = qBound(0.0f, volume, 1.0f);
    if (qFuzzyCompare(m_inputVolume, volume))
        return;
    m_inputVolume = volume;
    if (m_source)
        m_source->setVolume(volume);
    emit inputVolumeChanged();
}

void AudioManager::refreshDeviceLists() {
    auto toMap = [](const QList<QAudioDevice> &devices) {
        QVariantList result;
        for (const QAudioDevice &d : devices) {
            result.append(QVariantMap{
                {"id", QString::fromUtf8(d.id())},
                {"name", d.description()},
                {"isDefault", d.isDefault()},
            });
        }
        return result;
    };

    m_inputs = toMap(m_devices->audioInputs());
    m_outputs = toMap(m_devices->audioOutputs());
    emit audioInputsChanged();
    emit audioOutputsChanged();
}
