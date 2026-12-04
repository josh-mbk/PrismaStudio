#pragma once
#include "core/Export.h"
#include <QSettings>
#include <QString>

namespace prisma {

/// Réglages globaux (persistés via QSettings).
/// NB : la clé de stream est stockée en clair dans les réglages utilisateur.
struct PRISMA_EXPORT AppSettings {
    int canvasWidth = 1920, canvasHeight = 1080, fps = 30;
    int videoBitrateKbps = 6000, audioBitrateKbps = 160;
    QString encoder = "libx264";   // libx264, h264_nvenc, h264_qsv, h264_amf, h264_videotoolbox
    QString preset = "veryfast";   // utilisé par libx264 uniquement
    QString recordDir;             // dossier d'enregistrement
    QString recordFormat = "mkv";  // mkv | mp4
    QString ffmpegPath;            // vide = auto (PATH / dossier de l'application)
    QString streamUrl;             // rtmp://..., rtmps://... ou srt://...
    QString streamKey;             // ajoutée à l'URL pour RTMP

    static AppSettings load();
    void save() const;
};

} // namespace prisma
