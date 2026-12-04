#include "audio/AudioMixer.h"
#include <QAudioSink>
#include <QJsonArray>
#include <QMediaDevices>
#include <algorithm>
#include <cmath>

namespace prisma {

AudioMixer::AudioMixer(QObject* parent) : QObject(parent) {
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(10);
    connect(&m_timer, &QTimer::timeout, this, &AudioMixer::tick);
    m_clock.start();
    m_timer.start();
}

AudioMixer::~AudioMixer() { setMonitoring(false); }

AudioChannel* AudioMixer::addChannel(const QString& name) {
    auto* ch = new AudioChannel(name, this);
    m_channels.append(ch);
    emit channelsChanged();
    return ch;
}

AudioInputChannel* AudioMixer::addInput(const QAudioDevice& device, const QString& name) {
    auto* ch = new AudioInputChannel(device, name, this);
    m_channels.append(ch);
    emit channelsChanged();
    return ch;
}

void AudioMixer::removeChannel(AudioChannel* channel) {
    if (m_channels.removeOne(channel)) {
        channel->deleteLater();
        emit channelsChanged();
    }
}

void AudioMixer::setMonitoring(bool on) {
    if (on == (m_sink != nullptr))
        return;
    if (!on) {
        m_sink->stop();
        delete m_sink;
        m_sink = nullptr;
        m_sinkDevice = nullptr;
        return;
    }
    QAudioFormat f;
    f.setSampleRate(AudioChannel::kSampleRate);
    f.setChannelCount(2);
    f.setSampleFormat(QAudioFormat::Int16);
    m_sink = new QAudioSink(QMediaDevices::defaultAudioOutput(), f, this);
    m_sinkDevice = m_sink->start();
}

void AudioMixer::tick() {
    const qint64 target = m_clock.nsecsElapsed() * AudioChannel::kSampleRate / 1000000000LL;
    qint64 frames = target - m_produced;
    if (frames <= 0)
        return;
    if (frames > AudioChannel::kSampleRate / 2) {   // gros retard (mise en veille...) : on saute
        frames = AudioChannel::kSampleRate / 20;
        m_produced = target - frames;
    }
    m_produced += frames;

    m_buffer.assign(size_t(frames) * 2, 0.0f);
    for (AudioChannel* ch : std::as_const(m_channels))
        ch->mixInto(m_buffer.data(), int(frames));

    QByteArray pcm(int(frames) * 4, Qt::Uninitialized);
    auto* out = reinterpret_cast<qint16*>(pcm.data());
    float pl = 0, pr = 0;
    for (qint64 i = 0; i < frames; ++i) {
        const float l = std::clamp(m_buffer[size_t(i) * 2] * m_master, -1.0f, 1.0f);
        const float r = std::clamp(m_buffer[size_t(i) * 2 + 1] * m_master, -1.0f, 1.0f);
        pl = std::max(pl, std::abs(l));
        pr = std::max(pr, std::abs(r));
        out[i * 2] = qint16(l * 32767.0f);
        out[i * 2 + 1] = qint16(r * 32767.0f);
    }
    m_peakL = pl;
    m_peakR = pr;

    if (m_sinkDevice && m_sink->bytesFree() >= pcm.size())
        m_sinkDevice->write(pcm);
    emit audioReady(pcm);
}

QJsonObject AudioMixer::toJson() const {
    QJsonArray arr;
    for (const AudioChannel* ch : m_channels) {
        if (!ch->isDeviceInput())
            continue;
        arr.append(QJsonObject{{"name", ch->name()},
                               {"device", QString::fromLatin1(static_cast<const AudioInputChannel*>(ch)->deviceId().toHex())},
                               {"volume", ch->volume()},
                               {"muted", ch->muted()},
                               {"syncMs", ch->syncOffsetMs()}});
    }
    return {{"master", m_master}, {"inputs", arr}};
}

void AudioMixer::fromJson(const QJsonObject& json) {
    for (AudioChannel* ch : QList<AudioChannel*>(m_channels))
        if (ch->isDeviceInput()) {
            m_channels.removeOne(ch);
            delete ch;
        }
    m_master = float(json["master"].toDouble(1.0));
    const auto devices = QMediaDevices::audioInputs();
    for (const QJsonValue& v : json["inputs"].toArray()) {
        const QJsonObject o = v.toObject();
        const QByteArray id = QByteArray::fromHex(o["device"].toString().toLatin1());
        for (const QAudioDevice& d : devices) {
            if (d.id() != id)
                continue;
            AudioInputChannel* ch = new AudioInputChannel(d, o["name"].toString(d.description()), this);
            ch->setVolume(float(o["volume"].toDouble(1.0)));
            ch->setMuted(o["muted"].toBool());
            ch->setSyncOffsetMs(o["syncMs"].toInt());
            m_channels.append(ch);
            break;
        }
    }
    emit channelsChanged();
}

} // namespace prisma
