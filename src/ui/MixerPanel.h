#pragma once
#include "audio/AudioMixer.h"
#include <QFrame>
#include <QPointer>
#include <QTimer>
#include <QWidget>

class QVBoxLayout;
class QLabel;
class QSlider;
class QToolButton;
class QSpinBox;

/// Barre de niveau stéréo (échelle -60 dB .. 0 dB) avec retombée progressive.
class LevelBar : public QWidget {
    Q_OBJECT
public:
    explicit LevelBar(QWidget* parent = nullptr) : QWidget(parent) { setFixedHeight(14); }
    void setLevel(float left, float right);
protected:
    void paintEvent(QPaintEvent*) override;
private:
    float m_l = 0, m_r = 0;
};

/// Une tranche du mixeur : niveau, volume, muet, décalage de synchro, suppression.
class ChannelStrip : public QFrame {
    Q_OBJECT
public:
    ChannelStrip(prisma::AudioMixer* mixer, prisma::AudioChannel* channel, QWidget* parent = nullptr);
    void updateLevels();   // channel == nullptr -> tranche "Master"
private:
    prisma::AudioMixer* m_mixer;
    QPointer<prisma::AudioChannel> m_channel;
    bool m_isMaster;
    LevelBar* m_bar;
    QLabel* m_percent;
};

/// Panneau complet : une tranche par canal + master + ajout d'entrées + écoute.
class MixerPanel : public QWidget {
    Q_OBJECT
public:
    explicit MixerPanel(prisma::AudioMixer* mixer, QWidget* parent = nullptr);
private:
    void rebuild();
    prisma::AudioMixer* m_mixer;
    QWidget* m_strips;
    QTimer m_timer;
};
