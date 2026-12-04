#include "core/AppSettings.h"
#include <QStandardPaths>

namespace prisma {

AppSettings AppSettings::load() {
    QSettings s;
    AppSettings a;
    a.canvasWidth = s.value("video/width", a.canvasWidth).toInt();
    a.canvasHeight = s.value("video/height", a.canvasHeight).toInt();
    a.fps = s.value("video/fps", a.fps).toInt();
    a.videoBitrateKbps = s.value("output/videoBitrate", a.videoBitrateKbps).toInt();
    a.audioBitrateKbps = s.value("output/audioBitrate", a.audioBitrateKbps).toInt();
    a.encoder = s.value("output/encoder", a.encoder).toString();
    a.preset = s.value("output/preset", a.preset).toString();
    a.recordFormat = s.value("output/recordFormat", a.recordFormat).toString();
    a.ffmpegPath = s.value("output/ffmpegPath").toString();
    a.recordDir = s.value("output/recordDir",
                          QStandardPaths::writableLocation(QStandardPaths::MoviesLocation)).toString();
    a.streamUrl = s.value("stream/url").toString();
    a.streamKey = s.value("stream/key").toString();
    return a;
}

void AppSettings::save() const {
    QSettings s;
    s.setValue("video/width", canvasWidth);
    s.setValue("video/height", canvasHeight);
    s.setValue("video/fps", fps);
    s.setValue("output/videoBitrate", videoBitrateKbps);
    s.setValue("output/audioBitrate", audioBitrateKbps);
    s.setValue("output/encoder", encoder);
    s.setValue("output/preset", preset);
    s.setValue("output/recordFormat", recordFormat);
    s.setValue("output/ffmpegPath", ffmpegPath);
    s.setValue("output/recordDir", recordDir);
    s.setValue("stream/url", streamUrl);
    s.setValue("stream/key", streamKey);
}

} // namespace prisma
