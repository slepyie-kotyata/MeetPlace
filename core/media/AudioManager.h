#ifndef AUDIOMANAGER_H
#define AUDIOMANAGER_H

#include <QAudioDevice>
#include <QAudioSource>
#include <QByteArray>
#include <QMediaDevices>
#include <QObject>
#include <QTimer>
#include <QVariantList>

#include <functional>

class AudioManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList audioInputs READ audioInputs NOTIFY audioInputsChanged)
    Q_PROPERTY(QVariantList audioOutputs READ audioOutputs NOTIFY audioOutputsChanged)
    Q_PROPERTY(QString selectedInputId READ selectedInputId WRITE selectInput NOTIFY selectedInputChanged)
    Q_PROPERTY(QString selectedOutputId READ selectedOutputId WRITE selectOutput NOTIFY selectedOutputChanged)
    Q_PROPERTY(bool metering READ metering NOTIFY meteringChanged)
    Q_PROPERTY(float inputLevel READ inputLevel NOTIFY inputLevelChanged)
    Q_PROPERTY(float inputVolume READ inputVolume WRITE setInputVolume NOTIFY inputVolumeChanged)
    Q_PROPERTY(float inputThreshold READ inputThreshold WRITE setInputThreshold NOTIFY inputThresholdChanged)
    Q_PROPERTY(float outputVolume READ outputVolume WRITE setOutputVolume NOTIFY outputVolumeChanged)

  public:
    explicit AudioManager(QObject *parent = nullptr);
    ~AudioManager() override;

    QVariantList audioInputs() const;
    QVariantList audioOutputs() const;
    QString selectedInputId() const;
    QString selectedOutputId() const;
    bool metering() const;
    float inputLevel() const;
    float inputVolume() const;
    void setInputVolume(float volume);
    float inputThreshold() const {
        return m_inputThreshold;
    }
    void setInputThreshold(float threshold);
    QAudioDevice outputDevice() const;
    float outputVolume() const;
    void setOutputVolume(float volume);

    // индикатор микрофона в настройках
    Q_INVOKABLE void startMeter();
    Q_INVOKABLE void stopMeter();

  public slots:
    void selectInput(const QString &deviceId);
    void selectOutput(const QString &deviceId);
    void onMicToggleRequested(bool enable);

  signals:
    void audioInputsChanged();
    void audioOutputsChanged();
    void selectedInputChanged();
    void selectedOutputChanged();
    void meteringChanged();
    void inputLevelChanged(float level);
    void inputVolumeChanged();
    void inputThresholdChanged();
    void outputVolumeChanged();
    void captureStopped();
    void pcmAvailable(const QByteArray &pcm, const QAudioFormat &format);
    void micStateChanged(bool enabled);
    void mediaErrorOccurred(const QString &code, const QString &message);

  private slots:
    void handleInputsChanged();

  private:
    Qt::PermissionStatus ensureMicPermission(const std::function<void()> &onGrantedAsync);
    void updateCapture();
    void updateCaptureState();
    bool openInput();
    void closeInput();
    void refreshDeviceLists();
    void processSamples(const void *data, qsizetype bytes);

    QMediaDevices *m_devices = nullptr;
    QAudioSource *m_source = nullptr;
    QIODevice *m_io = nullptr;
    QTimer *m_timer = nullptr;
    QAudioDevice m_inputDevice;
    QAudioDevice m_outputDevice;
    QVariantList m_inputs;
    QVariantList m_outputs;
    float m_level = 0.0f;
    float m_inputVolume = 1.0f;
    float m_inputThreshold = 0.0f;
    float m_outputVolume = 1.0f;
    bool m_metering = false;
    bool m_meterRequested = false;
    bool m_callRequested = false;
    bool m_callCapturing = false;
    bool m_permissionPending = false;
};

#endif
