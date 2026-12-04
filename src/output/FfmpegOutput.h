#pragma once
#include "core/Export.h"
#include <QElapsedTimer>
#include <QImage>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

namespace prisma {

/// Encodage + écriture (fichier MP4/MKV) ou diffusion (RTMP/RTMPS/SRT) via un processus ffmpeg.
///
/// Principe : l'application compose les images et mixe l'audio elle-même, puis les envoie à ffmpeg :
///   - vidéo : RGBA brut sur stdin (pipe:0)
///   - audio : PCM s16le 48 kHz stéréo via un petit serveur TCP local (127.0.0.1)
/// ffmpeg se charge de l'encodage (x264 / NVENC / QSV / AMF / VideoToolbox), du multiplexage et du réseau.
/// Deux instances indépendantes permettent d'enregistrer ET de diffuser en même temps.
class PRISMA_EXPORT FfmpegOutput : public QObject {
    Q_OBJECT
public:
    struct Config {
        QString ffmpegPath;
        QString target;                   // chemin de fichier ou URL
        QString format = "matroska";      // matroska | mp4 | flv | mpegts
        QString encoder = "libx264";
        QString preset = "veryfast";
        int width = 1920, height = 1080, fps = 30;
        int videoBitrateKbps = 6000, audioBitrateKbps = 160;
        bool lowLatency = false;          // true pour le streaming
    };
    enum class State { Idle, Starting, Live, Stopping };

    explicit FfmpegOutput(QObject* parent = nullptr);
    ~FfmpegOutput() override;

    bool start(const Config& config, QString* error = nullptr);
    void stop();                          ///< arrêt propre asynchrone (finalise le fichier)
    void stopBlocking(int timeoutMs = 15000);

    State state() const { return m_state; }
    bool isActive() const { return m_state != State::Idle; }
    qint64 elapsedMs() const { return m_state == State::Live ? m_clock.elapsed() : 0; }
    int droppedFrames() const { return m_dropped; }

    static QStringList buildArguments(const Config& config, quint16 audioPort);
    static QString findFfmpeg(const QString& hint);

public slots:
    void pushVideoFrame(const QImage& rgbaFrame);
    void pushAudio(const QByteArray& pcm);

signals:
    void started();
    void finished(bool ok, const QString& message);

private:
    void onConnection();
    void onProcessFinished(int code, QProcess::ExitStatus status);
    void fail(const QString& message);
    void cleanup();

    Config m_cfg;
    State m_state = State::Idle;
    QProcess m_proc;
    QTcpServer m_server;
    QTcpSocket* m_audio = nullptr;
    QTimer m_watchdog;
    QElapsedTimer m_clock;
    qint64 m_written = 0;
    int m_dropped = 0;
    QStringList m_logTail;
    bool m_failed = false;
};

} // namespace prisma
