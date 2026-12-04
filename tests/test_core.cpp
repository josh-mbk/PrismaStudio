#include "audio/AudioChannel.h"
#include "core/Project.h"
#include "core/Registry.h"
#include "filters/BuiltinFilters.h"
#include "output/FfmpegOutput.h"
#include <QtTest>

using namespace prisma;

class CoreTests : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { registerBuiltinTypes(Registry::instance()); }

    void audioVolumeAndMute() {
        AudioChannel ch("test");
        QAudioFormat f;
        f.setSampleRate(48000); f.setChannelCount(2); f.setSampleFormat(QAudioFormat::Int16);
        QByteArray pcm(960 * 4, 0);
        auto* s = reinterpret_cast<qint16*>(pcm.data());
        for (int i = 0; i < 960 * 2; ++i) s[i] = 16384;           // 0.5
        ch.setVolume(0.5f);
        ch.pushRaw(pcm.constData(), pcm.size(), f);
        std::vector<float> out(480 * 2, 0.0f);
        ch.mixInto(out.data(), 480);
        QVERIFY(qAbs(out[0] - 0.25f) < 1e-3f);
        QVERIFY(qAbs(ch.peakLeft() - 0.25f) < 1e-3f);

        ch.setMuted(true);
        std::fill(out.begin(), out.end(), 0.0f);
        ch.mixInto(out.data(), 480);
        QCOMPARE(out[0], 0.0f);
    }

    void audioResamplesMonoFloat() {
        AudioChannel ch("rs");
        QAudioFormat f;
        f.setSampleRate(24000); f.setChannelCount(1); f.setSampleFormat(QAudioFormat::Float);
        QVector<float> mono(480, 0.25f);                          // 20 ms à 24 kHz -> ~960 trames à 48 kHz
        ch.pushRaw(reinterpret_cast<const char*>(mono.constData()), mono.size() * 4, f);
        ch.pushRaw(reinterpret_cast<const char*>(mono.constData()), mono.size() * 4, f);
        std::vector<float> out(480 * 2, 0.0f);
        ch.mixInto(out.data(), 480);
        QVERIFY(qAbs(out[0] - 0.25f) < 1e-3f);
        QVERIFY(qAbs(out[1] - 0.25f) < 1e-3f);                    // mono -> stéréo
        QVERIFY(qAbs(out[2 * 479] - 0.25f) < 1e-3f);
    }

    void audioSyncOffsetDelays() {
        AudioChannel ch("sync");
        ch.setSyncOffsetMs(50);
        QAudioFormat f;
        f.setSampleRate(48000); f.setChannelCount(2); f.setSampleFormat(QAudioFormat::Float);
        QVector<float> data(480 * 2, 0.5f);                       // 10 ms seulement
        ch.pushRaw(reinterpret_cast<const char*>(data.constData()), data.size() * 4, f);
        std::vector<float> out(480 * 2, 0.0f);
        ch.mixInto(out.data(), 480);
        QCOMPARE(out[0], 0.0f);                                   // tampon de retard pas encore plein : silence
    }

    void chromaKeyRemovesGreen() {
        ChromaKeyFilter key;
        key.setProps({});
        QImage img(2, 1, QImage::Format_ARGB32);
        img.setPixelColor(0, 0, QColor(0, 255, 0));
        img.setPixelColor(1, 0, QColor(200, 40, 40));
        const QImage out = key.apply(img);
        QVERIFY(out.pixelColor(0, 0).alpha() < 10);               // vert -> transparent
        QCOMPARE(out.pixelColor(1, 0).alpha(), 255);              // rouge -> conservé
    }

    void colorCorrectionIdentityIsNoop() {
        ColorCorrectionFilter f;
        f.setProps({});
        QImage img(4, 4, QImage::Format_ARGB32);
        img.fill(QColor(10, 20, 30));
        QCOMPARE(f.apply(img), img);
    }

    void projectRoundTrip() {
        Project p;
        auto src = Registry::instance().createSource("color", {{"width", 320}, {"height", 200}, {"color", "#ff112233"}}, "Fond");
        QVERIFY(src);
        auto item = std::make_shared<SceneItem>(src);
        item->x = 10; item->y = 20; item->w = 100; item->h = 50; item->sized = true;
        item->filters().append(Registry::instance().createFilter("mirror"));
        p.currentScene()->add(item);

        Project q;
        QVERIFY(q.fromJson(p.toJson(nullptr), nullptr));
        QCOMPARE(q.scenes.size(), 1);
        QCOMPARE(q.currentScene()->items.size(), 1);
        auto loaded = q.currentScene()->items[0];
        QCOMPARE(loaded->source()->name(), QString("Fond"));
        QCOMPARE(loaded->source()->prop("width").toInt(), 320);
        QCOMPARE(loaded->w, 100.0);
        QCOMPARE(loaded->filters().size(), 1);
        QCOMPARE(loaded->image().size(), QSize(320, 200));
    }

    void ffmpegArguments() {
        FfmpegOutput::Config c;
        c.target = "out.mkv";
        c.width = 1280; c.height = 720; c.fps = 60;
        const QStringList a = FfmpegOutput::buildArguments(c, 4242);
        QVERIFY(a.contains("tcp://127.0.0.1:4242"));
        QVERIFY(a.contains("1280x720"));
        QVERIFY(a.contains("libx264"));
        QCOMPARE(a.last(), QString("out.mkv"));
    }
};

QTEST_MAIN(CoreTests)
#include "test_core.moc"
