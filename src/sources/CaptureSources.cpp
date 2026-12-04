#include "sources/BuiltinSources.h"
#include <QAudioBuffer>
#include <QCameraDevice>
#include <QCapturableWindow>
#include <QGuiApplication>
#include <QMediaDevices>
#include <QScreen>
#include <QUrl>
#include "audio/AudioChannel.h"

namespace prisma {

// ---------------- Capture d'écran ----------------
ScreenCaptureSource::ScreenCaptureSource() {
    m_session.setVideoSink(sink());
    m_session.setScreenCapture(&m_capture);
}

ScreenCaptureSource::~ScreenCaptureSource() {
    m_capture.setActive(false);
    m_session.setScreenCapture(nullptr);
}

PropertyDefs ScreenCaptureSource::propertyDefs() const {
    PropertyDef::Choices choices;
    const auto screens = QGuiApplication::screens();
    for (int i = 0; i < screens.size(); ++i)
        choices.append({tr("Écran %1 — %2 (%3×%4)")
                            .arg(i + 1).arg(screens[i]->name())
                            .arg(screens[i]->size().width()).arg(screens[i]->size().height()),
                        i});
    return {PropertyDef::choice("screen", tr("Écran"), choices, 0)};
}

void ScreenCaptureSource::propsChanged() {
    const auto screens = QGuiApplication::screens();
    const int idx = prop("screen").toInt();
    m_capture.setActive(false);
    if (idx >= 0 && idx < screens.size()) {
        m_capture.setScreen(screens[idx]);
        m_capture.setActive(true);
    }
}

// ---------------- Capture de fenêtre ----------------
WindowCaptureSource::WindowCaptureSource() {
    m_session.setVideoSink(sink());
    m_session.setWindowCapture(&m_capture);
}

WindowCaptureSource::~WindowCaptureSource() {
    m_capture.setActive(false);
    m_session.setWindowCapture(nullptr);
}

PropertyDefs WindowCaptureSource::propertyDefs() const {
    PropertyDef::Choices choices{{tr("— Choisir une fenêtre —"), QString()}};
    for (const QCapturableWindow& w : QWindowCapture::capturableWindows())
        choices.append({w.description(), w.description()});
    return {PropertyDef::choice("window", tr("Fenêtre"), choices, QString())};
}

void WindowCaptureSource::propsChanged() {
    const QString wanted = prop("window").toString();
    m_capture.setActive(false);
    if (wanted.isEmpty())
        return;
    // La fenêtre est retrouvée par son titre : si elle est fermée, il suffit de rouvrir
    // les propriétés pour la sélectionner à nouveau.
    for (const QCapturableWindow& w : QWindowCapture::capturableWindows())
        if (w.description() == wanted) {
            m_capture.setWindow(w);
            m_capture.setActive(true);
            return;
        }
}

// ---------------- Caméra ----------------
CameraSource::CameraSource() { m_session.setVideoSink(sink()); }

CameraSource::~CameraSource() { m_session.setCamera(nullptr); }

PropertyDefs CameraSource::propertyDefs() const {
    PropertyDef::Choices devices{{tr("Caméra par défaut"), QString()}};
    for (const QCameraDevice& d : QMediaDevices::videoInputs())
        devices.append({d.description(), QString::fromLatin1(d.id().toHex())});
    PropertyDef::Choices res{{tr("Automatique"), QString()}, {"640×480", "640x480"},
                             {"1280×720 (HD)", "1280x720"}, {"1920×1080 (Full HD)", "1920x1080"}};
    return {PropertyDef::choice("device", tr("Périphérique"), devices, QString()),
            PropertyDef::choice("resolution", tr("Résolution"), res, QString())};
}

void CameraSource::propsChanged() {
    m_session.setCamera(nullptr);
    m_camera.reset();

    const QByteArray id = QByteArray::fromHex(prop("device").toString().toLatin1());
    QCameraDevice dev;
    for (const QCameraDevice& d : QMediaDevices::videoInputs())
        if (!id.isEmpty() && d.id() == id)
            dev = d;
    if (dev.isNull())
        dev = QMediaDevices::defaultVideoInput();
    if (dev.isNull())
        return;

    m_camera = std::make_unique<QCamera>(dev);

    const QStringList wh = prop("resolution").toString().split('x');
    if (wh.size() == 2) {
        const QSize want(wh[0].toInt(), wh[1].toInt());
        QCameraFormat best;
        for (const QCameraFormat& f : dev.videoFormats())
            if (f.resolution() == want && (best.isNull() || f.maxFrameRate() > best.maxFrameRate()))
                best = f;
        if (!best.isNull())
            m_camera->setCameraFormat(best);
    }
    m_session.setCamera(m_camera.get());
    m_camera->start();
}

// ---------------- Média (vidéo/audio) ----------------
MediaSource::MediaSource() {
    m_player.setVideoSink(sink());

    QAudioFormat fmt;
    fmt.setSampleRate(AudioChannel::kSampleRate);
    fmt.setChannelCount(2);
    fmt.setSampleFormat(QAudioFormat::Float);
    m_audioOut = new QAudioBufferOutput(fmt, this);
    m_player.setAudioBufferOutput(m_audioOut);
    connect(m_audioOut, &QAudioBufferOutput::audioBufferReceived, this, [this](const QAudioBuffer& b) {
        if (!b.isValid())
            return;
        if (AudioChannel* ch = audioChannel())
            ch->pushRaw(b.constData<char>(), b.byteCount(), b.format());
    });
}

MediaSource::~MediaSource() { m_player.stop(); }

PropertyDefs MediaSource::propertyDefs() const {
    return {PropertyDef::file("file", tr("Fichier média"),
                              tr("Médias (*.mp4 *.mkv *.mov *.avi *.webm *.mp3 *.wav *.flac *.ogg *.m4a)")),
            PropertyDef::boolean("loop", tr("Lecture en boucle"), true)};
}

void MediaSource::propsChanged() {
    m_player.setLoops(prop("loop").toBool() ? QMediaPlayer::Infinite : 1);
    const QString file = prop("file").toString();
    if (file == m_loadedFile)
        return;
    m_loadedFile = file;
    if (file.isEmpty()) {
        m_player.stop();
        m_player.setSource(QUrl());
        return;
    }
    m_player.setSource(QUrl::fromLocalFile(file));
    m_player.play();
}

} // namespace prisma
