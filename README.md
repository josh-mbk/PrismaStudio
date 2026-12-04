# Prisma Studio
**Logiciel créé par : Josué Mumbuku Mpewa**

Studio de capture, de mixage et de diffusion en direct.
C++17 · Qt 6.8 · CMake · encodage via ffmpeg · licence MIT.

## Fonctionnalités

| Domaine | Détail |
|---|---|
| **Sources** | Capture d'écran, capture de fenêtre, webcams/caméras, images, vidéos/médias, texte, couleur unie |
| **Scènes & calques** | Scènes multiples, superposition, déplacement / redimensionnement / rotation à la souris, ordre des calques, verrouillage, visibilité |
| **Filtres** | Correction colorimétrique (luminosité, contraste, saturation, gamma, opacité), **fond vert** (chroma key + anti-reflets), recadrage, miroir |
| **Audio** | Mixeur multi-sources (micro, son du bureau, audio des médias), volume, muet, **décalage de synchronisation (ms)**, vumètres, volume maître, écoute du mix |
| **Enregistrement** | MKV (recommandé) ou MP4 (fragmenté : lisible même après un crash) |
| **Streaming** | RTMP / RTMPS et SRT, enregistrement et diffusion **simultanés** |
| **Encodeurs** | x264 (CPU), NVENC, QSV, AMF, VideoToolbox |
| **Plugins** | Nouvelles sources, filtres et actions de menu via une bibliothèque dynamique (voir `docs/PLUGINS.md`) |

## Compiler

Prérequis : **CMake ≥ 3.21**, un compilateur C++17, **Qt ≥ 6.8** (modules Widgets, Multimedia, Network) et **ffmpeg** à l'exécution (dans le `PATH`, à côté de l'exécutable, ou indiqué dans *Paramètres > Sortie*). ffmpeg doit inclure `libx264` et, pour SRT, `libsrt`.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure      # tests unitaires
./build/bin/PrismaStudio
```

- **Linux** : `sudo apt install build-essential cmake ninja-build libgl1-mesa-dev libxkbcommon-dev libpulse-dev libasound2-dev ffmpeg` + Qt 6.8 (installeur officiel ou `aqtinstall`). Ajoutez `-DCMAKE_PREFIX_PATH=~/Qt/6.8.x/gcc_64` si besoin.
- **Windows** : Visual Studio 2022 + Qt 6.8 (MSVC). `cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.x/msvc2022_64`, puis `windeployqt build/bin/PrismaStudio.exe` pour embarquer les DLL Qt.
- **macOS** : `brew install cmake ffmpeg` + Qt 6.8. Autorisez caméra, micro et enregistrement d'écran dans *Réglages Système > Confidentialité* (ajoutez les clés `NSCameraUsageDescription` / `NSMicrophoneUsageDescription` à un `Info.plist` si vous distribuez un `.app`).

## Architecture

```
src/
├─ core/      Modèle : Source, Filter, SceneItem, Scene, Project (JSON), Compositor, Registry, réglages
├─ sources/   Sources intégrées (capture, caméra, média, image, texte, couleur)
├─ filters/   Filtres intégrés
├─ audio/     AudioChannel (conversion + ré-échantillonnage + sync), AudioMixer (mix temps réel)
├─ output/    FfmpegOutput : encodage / fichier / réseau
├─ plugin/    IPrismaPlugin, PluginHost, PluginManager
├─ ui/        Interface Qt Widgets (fenêtre, aperçu interactif, mixeur, dialogues)
└─ main.cpp
plugins/example_plugin/   Plugin modèle (source Horloge + filtre Inversion + menu)
tests/                    Tests QtTest
```

`prisma_core` est une bibliothèque partagée (tout sauf l'interface) : l'application **et** les plugins s'y lient.

**Flux vidéo** : chaque source expose sa dernière image → `SceneItem` applique les filtres (avec cache par image) → `Compositor` dessine la scène (QPainter) → l'image alimente l'aperçu et les sorties.

**Flux audio** : chaque canal convertit son entrée en float stéréo 48 kHz → `AudioMixer` mixe des blocs de 10 ms cadencés sur l'horloge système → PCM 16 bits envoyé aux sorties.

**Sorties** : `FfmpegOutput` lance ffmpeg ; la vidéo (RGBA brut) passe par `stdin`, l'audio par un socket TCP local. L'horloge de sortie répète des images si le rendu prend du retard, ce qui garde audio et vidéo synchronisés. Le pipeline (MKV, MP4, FLV, MPEG-TS ; h264 + aac) a été validé avec un vrai ffmpeg.

## Utilisation rapide

1. **Sources > +** : ajoutez une capture d'écran, une webcam, etc. Déplacez/redimensionnez dans l'aperçu (coins : proportionnel, **Maj** : libre).
2. Clic droit sur une source : *Filtres…* (fond vert, couleurs), ajuster à l'écran, rotation, verrouillage.
3. **Mixeur audio** : *+ Entrée audio* pour ajouter micro / son du bureau ; réglez volume, muet et *Décalage audio*.
4. **Paramètres** : résolution, FPS, encodeur, débits, dossier d'enregistrement, URL + clé de stream.
5. **Démarrer l'enregistrement** / **Démarrer la diffusion**.

Formats d'URL : `rtmp://live.twitch.tv/app` (+ clé) · `rtmps://…` · `srt://hote:9000?streamid=…`.

## Limites connues

- **Son du bureau** : Qt n'offre pas de capture « loopback » universelle. Sous Linux (PulseAudio/PipeWire), choisissez l'entrée « Monitor of … » ; sous Windows, « Mixage stéréo » ou un câble audio virtuel ; sous macOS, un pilote virtuel (BlackHole, Loopback). Une capture WASAPI native pourrait être ajoutée via un plugin.
- **Rendu CPU** : le compositing et les filtres sont logiciels (simple et portable) ; 1080p30 est visé, 4K dépendra de la machine.
- **Capture de fenêtre** : repérée par son titre ; si elle est fermée puis rouverte, resélectionnez-la dans les propriétés.
- **Clé de stream** stockée en clair dans les réglages utilisateur.
- Pas (encore) de transitions entre scènes, de mode Studio, ni de volume/muet persistants pour l'audio des médias.

## Pistes d'évolution

Transitions, mode Studio, capture loopback native, filtres GPU (shaders), raccourcis clavier globaux, navigateur intégré, multi-sorties, traductions Qt Linguist.

## Licence

MIT — voir `LICENSE`.
