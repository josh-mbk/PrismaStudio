#pragma once
#include "core/Export.h"
#include "audio/AudioChannel.h"
#include <QByteArray>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QList>
#include <QTimer>
#include <vector>

class QAudioSink;
class QIODevice;

namespace prisma {

/// Mixeur multi-sources. Un timer précis tire des blocs de 10 ms de chaque canal, les additionne,
/// applique le volume maître et émet du PCM 16 bits stéréo 48 kHz (audioReady) vers les sorties.
/// La cadence suit l'horloge système (pas de dérive cumulée).
class PRISMA_EXPORT AudioMixer : public QObject {
    Q_OBJECT
public:
    explicit AudioMixer(QObject* parent = nullptr);
    ~AudioMixer() override;

    AudioChannel* addChannel(const QString& name);                              ///< canal générique (sources)
    AudioInputChannel* addInput(const QAudioDevice& device, const QString& name); ///< micro / loopback
    void removeChannel(AudioChannel* channel);
    QList<AudioChannel*> channels() const { return m_channels; }

    float masterVolume() const { return m_master; }
    void setMasterVolume(float v) { m_master = qBound(0.0f, v, 2.0f); }
    float masterPeakLeft() const { return m_peakL; }
    float masterPeakRight() const { return m_peakR; }

    bool monitoring() const { return m_sink != nullptr; }
    void setMonitoring(bool on);   ///< écoute du mix sur la sortie audio par défaut

    QJsonObject toJson() const;
    void fromJson(const QJsonObject& json);

signals:
    void channelsChanged();
    void audioReady(const QByteArray& pcmS16Stereo48k);

private:
    void tick();

    QList<AudioChannel*> m_channels;
    QTimer m_timer;
    QElapsedTimer m_clock;
    qint64 m_produced = 0;
    float m_master = 1.0f;
    float m_peakL = 0, m_peakR = 0;
    std::vector<float> m_buffer;
    QAudioSink* m_sink = nullptr;
    QIODevice* m_sinkDevice = nullptr;
};

} // namespace prisma
