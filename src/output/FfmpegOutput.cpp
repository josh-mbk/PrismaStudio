#include "output/FfmpegOutput.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

namespace prisma {

FfmpegOutput::FfmpegOutput(QObject* parent) : QObject(parent) {
    m_watchdog.setSingleShot(true);
    connect(&m_watchdog, &QTimer::timeout, this, [this] {
        if (m_state == State::Starting)
            fail(tr("ffmpeg n'a pas démarré correctement.\n%1").arg(m_logTail.join('\n')));
        else if (m_state == State::Stopping)
            m_proc.kill();
    });
    connect(&m_server, &QTcpServer::newConnection, this, &FfmpegOutput::onConnection);
    connect(&m_proc, &QProcess::finished, this, &FfmpegOutput::onProcessFinished);
    connect(&m_proc, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            fail(tr("Impossible de lancer ffmpeg (%1). Vérifiez son installation ou le chemin dans les paramètres.")
                     .arg(m_proc.program()));
    });
    connect(&m_proc, &QProcess::readyReadStandardError, this, [this] {
        for (const QByteArray& line : m_proc.readAllStandardError().split('\n')) {
            const QString s = QString::fromLocal8Bit(line).trimmed();
            if (s.isEmpty()) continue;
            m_logTail.append(s);
            while (m_logTail.size() > 12) m_logTail.removeFirst();
        }
    });
}

FfmpegOutput::~FfmpegOutput() { stopBlocking(5000); }

QString FfmpegOutput::findFfmpeg(const QString& hint) {
    if (!hint.isEmpty() && QFileInfo::exists(hint))
        return hint;
    const QString inPath = QStandardPaths::findExecutable("ffmpeg");
    if (!inPath.isEmpty())
        return inPath;
    const QString local = QStandardPaths::findExecutable("ffmpeg", {QCoreApplication::applicationDirPath()});
    return local; // vide si introuvable
}

QStringList FfmpegOutput::buildArguments(const Config& c, quint16 audioPort) {
    QStringList a{"-hide_banner", "-loglevel", "warning", "-nostats", "-y"};

    // Entrée 0 : audio via TCP (ffmpeg s'y connecte en premier : cela signale qu'il est prêt)
    a << "-thread_queue_size" << "512" << "-f" << "s16le" << "-ar" << "48000" << "-ac" << "2"
      << "-i" << QString("tcp://127.0.0.1:%1").arg(audioPort);
    // Entrée 1 : vidéo brute sur stdin
    a << "-thread_queue_size" << "512" << "-f" << "rawvideo" << "-pix_fmt" << "rgba"
      << "-video_size" << QString("%1x%2").arg(c.width).arg(c.height)
      << "-framerate" << QString::number(c.fps) << "-i" << "pipe:0";
    a << "-map" << "1:v:0" << "-map" << "0:a:0";

    // Vidéo
    a << "-c:v" << c.encoder;
    if (c.encoder == "libx264") {
        a << "-preset" << c.preset;
        if (c.lowLatency) a << "-tune" << "zerolatency";
    }
    a << "-pix_fmt" << "yuv420p"
      << "-b:v" << QString("%1k").arg(c.videoBitrateKbps)
      << "-maxrate" << QString("%1k").arg(c.videoBitrateKbps)
      << "-bufsize" << QString("%1k").arg(c.videoBitrateKbps * 2)
      << "-g" << QString::number(c.fps * 2)
      << "-r" << QString::number(c.fps) << "-fps_mode" << "cfr";

    // Audio
    a << "-c:a" << "aac" << "-b:a" << QString("%1k").arg(c.audioBitrateKbps) << "-ar" << "48000" << "-ac" << "2";

    // Conteneur
    if (c.format == "mp4")
        a << "-movflags" << "+frag_keyframe+empty_moov+default_base_moof"; // lisible même après un crash
    if (c.format == "flv")
        a << "-flvflags" << "no_duration_filesize";
    a << "-f" << c.format << c.target;
    return a;
}

bool FfmpegOutput::start(const Config& config, QString* error) {
    if (m_state != State::Idle) {
        if (error) *error = tr("Sortie déjà active.");
        return false;
    }
    m_cfg = config;
    m_cfg.ffmpegPath = findFfmpeg(config.ffmpegPath);
    if (m_cfg.ffmpegPath.isEmpty()) {
        if (error) *error = tr("ffmpeg est introuvable. Installez-le ou indiquez son chemin dans Paramètres > Sortie.");
        return false;
    }
    if (m_cfg.target.isEmpty()) {
        if (error) *error = tr("Aucune destination définie.");
        return false;
    }
    if (!m_cfg.target.contains("://"))
        QDir().mkpath(QFileInfo(m_cfg.target).absolutePath());

    if (!m_server.listen(QHostAddress::LocalHost, 0)) {
        if (error) *error = tr("Impossible d'ouvrir le port audio local : %1").arg(m_server.errorString());
        return false;
    }
    m_failed = false;
    m_logTail.clear();
    m_written = 0;
    m_dropped = 0;
    m_state = State::Starting;
    m_proc.setProgram(m_cfg.ffmpegPath);
    m_proc.setArguments(buildArguments(m_cfg, m_server.serverPort()));
    m_proc.start();
    m_watchdog.start(20000);
    return true;
}

void FfmpegOutput::onConnection() {
    if (m_audio || m_state != State::Starting)
        return;
    m_audio = m_server.nextPendingConnection();
    m_server.close();
    m_watchdog.stop();
    m_state = State::Live;
    m_clock.start();      // t = 0 pour l'audio ET la vidéo
    emit started();
}

void FfmpegOutput::pushAudio(const QByteArray& pcm) {
    if (m_state != State::Live || !m_audio)
        return;
    if (m_audio->bytesToWrite() > 4 * 1024 * 1024)
        return;           // ffmpeg ne suit pas : on abandonne ce bloc
    m_audio->write(pcm);
}

void FfmpegOutput::pushVideoFrame(const QImage& frame) {
    if (m_state != State::Live || frame.isNull())
        return;
    // Le nombre de trames à avoir écrites à cet instant découle de l'horloge : si le rendu a pris du
    // retard on répète la dernière image, ce qui garde l'audio et la vidéo synchronisés.
    const qint64 due = m_clock.nsecsElapsed() * m_cfg.fps / 1000000000LL + 1;
    qint64 count = due - m_written;
    if (count <= 0)
        return;
    count = qMin<qint64>(count, 4);
    const QImage img = (frame.size() == QSize(m_cfg.width, m_cfg.height) &&
                        frame.format() == QImage::Format_RGBA8888_Premultiplied)
                           ? frame
                           : frame.scaled(m_cfg.width, m_cfg.height)
                                 .convertToFormat(QImage::Format_RGBA8888_Premultiplied);
    const qint64 bytes = img.sizeInBytes();
    for (qint64 i = 0; i < count; ++i) {
        if (m_proc.bytesToWrite() > bytes * 4) {   // encodeur trop lent
            ++m_dropped;
            break;
        }
        m_proc.write(reinterpret_cast<const char*>(img.constBits()), bytes);
        ++m_written;
    }
}

void FfmpegOutput::stop() {
    switch (m_state) {
    case State::Idle:
    case State::Stopping:
        return;
    case State::Starting:
        m_proc.kill();
        return;
    case State::Live:
        m_state = State::Stopping;
        m_proc.closeWriteChannel();          // fin du flux vidéo -> ffmpeg termine et finalise le fichier
        if (m_audio)
            m_audio->disconnectFromHost();
        m_watchdog.start(20000);
        return;
    }
}

void FfmpegOutput::stopBlocking(int timeoutMs) {
    if (m_state == State::Idle)
        return;
    stop();
    if (m_proc.state() != QProcess::NotRunning && !m_proc.waitForFinished(timeoutMs))
        m_proc.kill(), m_proc.waitForFinished(2000);
}

void FfmpegOutput::cleanup() {
    m_watchdog.stop();
    m_server.close();
    if (m_audio) {
        m_audio->deleteLater();
        m_audio = nullptr;
    }
    m_state = State::Idle;
}

void FfmpegOutput::fail(const QString& message) {
    if (m_failed)
        return;
    m_failed = true;
    if (m_proc.state() != QProcess::NotRunning)
        m_proc.kill();
    cleanup();
    emit finished(false, message);
}

void FfmpegOutput::onProcessFinished(int code, QProcess::ExitStatus status) {
    if (m_failed)
        return;
    const State before = m_state;
    cleanup();
    if (before == State::Stopping && code == 0)
        emit finished(true, QString());
    else if (before == State::Stopping && status == QProcess::NormalExit)
        emit finished(true, m_logTail.join('\n'));
    else
        emit finished(false, tr("ffmpeg s'est arrêté (code %1).\n%2").arg(code).arg(m_logTail.join('\n')));
}

} // namespace prisma
