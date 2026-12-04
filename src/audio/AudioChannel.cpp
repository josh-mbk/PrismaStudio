#include "audio/AudioChannel.h"
#include <QAudioSource>
#include <QIODevice>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace prisma {

AudioChannel::AudioChannel(const QString& name, QObject* parent) : QObject(parent), m_name(name) {}

void AudioChannel::setSyncOffsetMs(int ms) {
    ms = std::clamp(ms, 0, 5000);
    if (ms == m_syncMs)
        return;
    m_syncMs = ms;
    m_fifo.clear();     // re-synchronisation : on remplit à nouveau le tampon de retard
    m_primed = false;
    m_pos = 0;
}

void AudioChannel::pushRaw(const char* data, qsizetype bytes, const QAudioFormat& fmt) {
    const int ch = fmt.channelCount();
    const int bps = fmt.bytesPerSample();
    if (ch <= 0 || bps <= 0 || fmt.sampleRate() <= 0 || bytes <= 0)
        return;
    const qsizetype n = bytes / (qsizetype(bps) * ch);
    if (n <= 0)
        return;

    // 1) Décodage -> float stéréo
    std::vector<float> src(size_t(n) * 2);
    auto sample = [&](qsizetype frame, int c) -> float {
        const char* p = data + (frame * ch + c) * bps;
        switch (fmt.sampleFormat()) {
        case QAudioFormat::UInt8:
            return (float(*reinterpret_cast<const quint8*>(p)) - 128.0f) / 128.0f;
        case QAudioFormat::Int16: {
            qint16 v; std::memcpy(&v, p, 2); return v / 32768.0f;
        }
        case QAudioFormat::Int32: {
            qint32 v; std::memcpy(&v, p, 4); return float(v / 2147483648.0);
        }
        case QAudioFormat::Float: {
            float v; std::memcpy(&v, p, 4); return v;
        }
        default: return 0.0f;
        }
    };
    for (qsizetype i = 0; i < n; ++i) {
        const float l = sample(i, 0);
        const float r = ch >= 2 ? sample(i, 1) : l;
        src[size_t(i) * 2] = l;
        src[size_t(i) * 2 + 1] = r;
    }

    // 2) Ré-échantillonnage linéaire avec état conservé entre les blocs
    if (fmt.sampleRate() == kSampleRate) {
        m_fifo.insert(m_fifo.end(), src.begin(), src.end());
    } else {
        const double step = double(fmt.sampleRate()) / kSampleRate;
        auto at = [&](qsizetype i, int c) -> float {
            if (i < 0) return c == 0 ? m_lastL : m_lastR;
            return src[size_t(i) * 2 + c];
        };
        while (m_pos < double(n - 1)) {
            const qsizetype i0 = qsizetype(std::floor(m_pos));
            const float f = float(m_pos - double(i0));
            m_fifo.push_back(at(i0, 0) + (at(i0 + 1, 0) - at(i0, 0)) * f);
            m_fifo.push_back(at(i0, 1) + (at(i0 + 1, 1) - at(i0, 1)) * f);
            m_pos += step;
        }
        m_pos -= double(n);
        m_lastL = src[size_t(n - 1) * 2];
        m_lastR = src[size_t(n - 1) * 2 + 1];
    }

    // 3) Protection contre une croissance infinie (source plus rapide que le mixeur)
    const size_t maxSamples = size_t(m_syncMs) * (kSampleRate / 1000) * 2 + size_t(kSampleRate); // retard + 0,5 s
    if (m_fifo.size() > maxSamples)
        m_fifo.erase(m_fifo.begin(), m_fifo.begin() + (m_fifo.size() - maxSamples));
}

void AudioChannel::mixInto(float* out, int frames) {
    const size_t need = size_t(frames) * 2;
    const size_t delay = size_t(m_syncMs) * (kSampleRate / 1000) * 2;
    const float gain = m_muted ? 0.0f : m_volume;
    float pl = 0, pr = 0;

    if (!m_primed && m_fifo.size() >= delay + need)
        m_primed = true;     // le tampon de retard est plein : la lecture démarre

    if (m_primed) {
        const size_t n = std::min(need, m_fifo.size()) & ~size_t(1);
        for (size_t i = 0; i < n; i += 2) {
            const float l = m_fifo.front() * gain; m_fifo.pop_front();
            const float r = m_fifo.front() * gain; m_fifo.pop_front();
            out[i] += l;
            out[i + 1] += r;
            pl = std::max(pl, std::abs(l));
            pr = std::max(pr, std::abs(r));
        }
        // si n < need : sous-alimentation, le reste est du silence (pas de re-priming)
    }
    m_peakL = pl;
    m_peakR = pr;
}

// ---------------- AudioInputChannel ----------------
AudioInputChannel::AudioInputChannel(const QAudioDevice& device, const QString& name, QObject* parent)
    : AudioChannel(name, parent), m_device(device) {
    QAudioFormat f;
    f.setSampleRate(kSampleRate);
    f.setChannelCount(2);
    f.setSampleFormat(QAudioFormat::Int16);
    if (!device.isFormatSupported(f))
        f = device.preferredFormat();
    m_format = f;
    m_source = new QAudioSource(device, f, this);
    m_io = m_source->start();
    if (m_io)
        connect(m_io, &QIODevice::readyRead, this, [this] {
            const QByteArray d = m_io->readAll();
            pushRaw(d.constData(), d.size(), m_format);
        });
}

AudioInputChannel::~AudioInputChannel() {
    if (m_source)
        m_source->stop();
}

} // namespace prisma
