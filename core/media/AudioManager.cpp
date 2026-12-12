#include "AudioManager.h"

#include <QMediaDevices>
#include <QMediaFormat>
#include <QPermissions>

#include <QGuiApplication>

#include <algorithm>

AudioManager::AudioManager(QObject *parent)
    : QObject(parent), m_devices(new QMediaDevices(this)), m_timer(new QTimer(this)) {
    refreshDeviceLists();
    connect(m_devices, &QMediaDevices::audioInputsChanged, this, &AudioManager::handleInputsChanged);
    connect(m_devices, &QMediaDevices::audioOutputsChanged, this, &AudioManager::refreshDeviceLists);

    m_timer->setInterval(30);
    connect(m_timer, &QTimer::timeout, this, [this] {
        if (!m_io)
            return;
        // Drain enough for high-rate multichannel PCM without monopolizing the
        // event loop. Signals may synchronously stop or replace the source.
        const auto *source = m_source;
        char buf[4096];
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

void AudioManager::selectInput(const QString &deviceId) {
    m_inputDevice = findDevice(m_inputs, deviceId);
    if (m_inputDevice.isNull())
        m_inputDevice = QMediaDevices::defaultAudioInput();
    emit selectedInputChanged();
    if (m_metering) {
        stopMeter();
        startMeter();
    }
    qDebug() << "Input device:" << m_inputDevice.description();
}

void AudioManager::selectOutput(const QString &deviceId) {
    m_outputDevice = findDevice(m_outputs, deviceId);
    if (m_outputDevice.isNull())
        m_outputDevice = QMediaDevices::defaultAudioOutput();
    emit selectedOutputChanged();
    qDebug() << "Output device:" << m_outputDevice.description()
             << "preferred:" << m_outputDevice.preferredFormat().sampleRate() << "Hz";
}

void AudioManager::startMeter() {
    if (m_metering)
        stopMeter();
    const auto generation = ++m_meterRequestGeneration;

    switch (ensureMicPermission([this, generation] {
        if (generation == m_meterRequestGeneration)
            startMeter();
    })) {
    case Qt::PermissionStatus::Granted:
        openInput();
        return;
    case Qt::PermissionStatus::Undetermined:
        return;
    case Qt::PermissionStatus::Denied:
        return;
    }
}

Qt::PermissionStatus AudioManager::ensureMicPermission(const std::function<void()> &onGrantedAsync) {
    QMicrophonePermission micPermission;
    switch (qGuiApp->checkPermission(micPermission)) {
    case Qt::PermissionStatus::Undetermined:
        qGuiApp->requestPermission(micPermission, this, [this, onGrantedAsync] {
            if (qGuiApp->checkPermission(QMicrophonePermission{}) == Qt::PermissionStatus::Granted)
                onGrantedAsync();
            else
                emit mediaErrorOccurred(QStringLiteral("permission-denied"), QStringLiteral("Нет доступа к микрофону"));
        });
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

void AudioManager::resumeMicEnable() {
    if (!m_awaitingMicPermission)
        return;
    m_awaitingMicPermission = false;
    if (m_source) {
        emit micStateChanged(true);
        return;
    }
    if (openInput())
        emit micStateChanged(true);
}

bool AudioManager::openInput() {
    if (m_inputDevice.isNull()) {
        m_inputDevice = QMediaDevices::defaultAudioInput();
        emit selectedInputChanged();
    }

    const QAudioFormat fmt = m_inputDevice.preferredFormat();
    qDebug() << "Mic start:" << m_inputDevice.description() << fmt.sampleRate() << "Hz," << fmt.channelCount() << "ch,"
             << "fmt:" << fmt.sampleFormat();

    m_source = new QAudioSource(m_inputDevice, fmt, this);
    m_source->setVolume(m_inputVolume);
    m_io = m_source->start();
    if (!m_io) {
        qWarning() << "Failed to start audio input";
        m_source->deleteLater();
        m_source = nullptr;
        emit mediaErrorOccurred(QStringLiteral("open-failed"),
                                QStringLiteral("Не удалось открыть микрофон: %1").arg(m_inputDevice.description()));
        return false;
    }
    m_timer->start();
    m_metering = true;
    emit meteringChanged();
    return true;
}

void AudioManager::closeInput() {
    if (!m_source)
        return;
    m_timer->stop();
    m_source->stop();
    m_io = nullptr;
    m_source->deleteLater();
    m_source = nullptr;
    m_metering = false;
    if (m_level != 0.0f) {
        m_level = 0.0f;
        emit inputLevelChanged(m_level);
    }
    emit meteringChanged();
}

void AudioManager::onMicToggleRequested(bool enable) {
    if (enable) {
        if (m_source) {
            emit micStateChanged(true);
            return;
        }
        m_awaitingMicPermission = true;
        switch (ensureMicPermission([this] { resumeMicEnable(); })) {
        case Qt::PermissionStatus::Granted:
            m_awaitingMicPermission = false;
            if (openInput())
                emit micStateChanged(true);
            return;
        case Qt::PermissionStatus::Undetermined:
            return;
        case Qt::PermissionStatus::Denied:
            m_awaitingMicPermission = false;
            return;
        }
        return;
    }

    m_awaitingMicPermission = false;
    if (m_source) {
        closeInput();
        emit micStateChanged(false);
    }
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
        emit micStateChanged(false);
        emit mediaErrorOccurred(QStringLiteral("device-lost"),
                                QStringLiteral("Микрофон отключён: %1").arg(QString::fromUtf8(activeId)));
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
    ++m_meterRequestGeneration;
    closeInput();
}

AudioManager::~AudioManager() {
    stopMeter();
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

QAudioDevice AudioManager::findDevice(const QVariantList &list, const QString &deviceId) const {
    Q_UNUSED(list);
    const auto search = [](const QList<QAudioDevice> &devices, const QString &id) {
        for (const QAudioDevice &d : devices)
            if (QString::fromUtf8(d.id()) == id)
                return d;
        return QAudioDevice{};
    };
    QAudioDevice d = search(m_devices->audioInputs(), deviceId);
    if (!d.isNull())
        return d;
    return search(m_devices->audioOutputs(), deviceId);
}
