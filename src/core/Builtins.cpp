#include "core/Registry.h"
#include "filters/BuiltinFilters.h"
#include "sources/BuiltinSources.h"

namespace prisma {

void registerBuiltinTypes(Registry& r) {
    r.registerSource("screen", QObject::tr("Capture d'écran"), [] { return new ScreenCaptureSource; });
    r.registerSource("window", QObject::tr("Capture de fenêtre"), [] { return new WindowCaptureSource; });
    r.registerSource("camera", QObject::tr("Caméra / Webcam"), [] { return new CameraSource; });
    r.registerSource("media", QObject::tr("Vidéo / Média"), [] { return new MediaSource; });
    r.registerSource("image", QObject::tr("Image"), [] { return new ImageSource; });
    r.registerSource("text", QObject::tr("Texte"), [] { return new TextSource; });
    r.registerSource("color", QObject::tr("Couleur unie"), [] { return new ColorSource; });

    r.registerFilter("color_correction", QObject::tr("Correction colorimétrique"),
                     [] { return new ColorCorrectionFilter; });
    r.registerFilter("chroma_key", QObject::tr("Fond vert (Chroma key)"),
                     [] { return new ChromaKeyFilter; });
    r.registerFilter("crop", QObject::tr("Recadrage"), [] { return new CropFilter; });
    r.registerFilter("mirror", QObject::tr("Miroir / Retournement"), [] { return new MirrorFilter; });
}

} // namespace prisma
