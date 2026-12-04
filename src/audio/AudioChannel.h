#pragma once
#include "core/Export.h"
#include <QAudioDevice>
#include <QAudioFormat>
#include <QObject>
#include <deque>

class QAudioSource;
class QIODevice;

namespace prisma {

/// Un canal du mixeur audio. Reçoit de l'audio dans n'importe quel format (entier/flottant,
/// mono/stéréo, toute fréquence), le convertit en float stéréo 48 kHz et le met en file d'attente.
/// Le mixeur vient ensuite "tirer" des blocs réguliers via mixInto().
class PRISMA_EXPORT AudioChannel : public QObject {
    Q_OBJECT
public:
    static constexpr int kSampleRate = 48000;

    explicit AudioChannel(const QString& name, QObject* parent = nullptr);

    const QString& name() const { return m_name; }
    void setName(const QString& n) { m_name = n; emit changed(); }

    float volume() const { return m_volume; }
    void setVolume(float v) { m_volume = qBound(0.0f, v, 4.0f); }
    bool muted() const { return m_muted; }
    void setMuted(bool m) { m_muted = m; }

    /// Décalage de synchronisation en ms (retarde ce canal pour l'aligner sur la vidéo).
    int syncOffsetMs() const { return m_syncMs; }
    void setSyncOffsetMs(int ms);

    /// Niveaux crête du dernier bloc mixé (0..1+, après volume/mute).
    float peakLeft() const { return m_peakL; }
    float peakRight() const { return m_peakR; }

    /// Injecte des échantillons bruts (appelé par la source audio).
    void pushRaw(const char* data, qsizetype bytes, const QAudioFormat& format);
    /// Additionne `frames` trames stéréo entrelacées dans `out`.
    void mixInto(float* out, int frames);

    /// true pour les entrées matérielles (micro, loopback) sauvegardées dans le projet.
    virtual bool isDeviceInput() const { return false; }

signals:
    void changed();

private:
    QString m_name;
    float m_volume = 1.0f;
    bool m_muted = false;
    int m_syncMs = 0;
    float m_peakL = 0, m_peakR = 0;

    std::deque<float> m_fifo;   // stéréo entrelacé 48 kHz
    bool m_primed = false;
    double m_pos = 0;           // position de ré-échantillonnage (état entre deux blocs)
    float m_lastL = 0, m_lastR = 0;
};

/// Canal alimenté par un périphérique d'entrée (micro, ou "moniteur"/loopback pour le son du bureau).
class PRISMA_EXPORT AudioInputChannel : public AudioChannel {
    Q_OBJECT
public:
    AudioInputChannel(const QAudioDevice& device, const QString& name, QObject* parent = nullptr);
    ~AudioInputChannel() override;
    bool isDeviceInput() const override { return true; }
    QByteArray deviceId() const { return m_device.id(); }

private:
    QAudioDevice m_device;
    QAudioFormat m_format;
    QAudioSource* m_source = nullptr;
    QIODevice* m_io = nullptr;
};

} // namespace prisma
