#include "ui/MixerPanel.h"
#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMediaDevices>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

using namespace prisma;

// ---------------- LevelBar ----------------
static float levelToFraction(float peak) {
    const float db = 20.0f * std::log10(std::max(peak, 1e-5f));
    return std::clamp((db + 60.0f) / 60.0f, 0.0f, 1.0f);
}

void LevelBar::setLevel(float left, float right) {
    m_l = std::max(levelToFraction(left), m_l - 0.04f);
    m_r = std::max(levelToFraction(right), m_r - 0.04f);
    update();
}

void LevelBar::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(40, 40, 46));
    QLinearGradient g(0, 0, width(), 0);
    g.setColorAt(0.0, QColor(60, 200, 90));
    g.setColorAt(0.75, QColor(230, 210, 60));
    g.setColorAt(1.0, QColor(235, 60, 60));
    const int h = height() / 2 - 1;
    p.fillRect(QRectF(0, 0, width() * m_l, h), g);
    p.fillRect(QRectF(0, h + 2, width() * m_r, h), g);
}

// ---------------- ChannelStrip ----------------
ChannelStrip::ChannelStrip(AudioMixer* mixer, AudioChannel* ch, QWidget* parent)
    : QFrame(parent), m_mixer(mixer), m_channel(ch), m_isMaster(ch == nullptr) {
    setFrameShape(QFrame::StyledPanel);
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(8, 6, 8, 6);
    lay->setSpacing(4);

    auto* head = new QHBoxLayout;
    auto* name = new QLabel(ch ? ch->name() : tr("Master"));
    QFont f = name->font();
    f.setBold(true);
    name->setFont(f);
    head->addWidget(name, 1);
    if (ch && ch->isDeviceInput()) {
        auto* rm = new QToolButton;
        rm->setText("✕");
        rm->setToolTip(tr("Retirer cette entrée"));
        head->addWidget(rm);
        connect(rm, &QToolButton::clicked, this, [mixer, p = m_channel] {
            if (p)
                mixer->removeChannel(p);
        });
    }
    lay->addLayout(head);

    m_bar = new LevelBar;
    lay->addWidget(m_bar);

    auto* row = new QHBoxLayout;
    auto* vol = new QSlider(Qt::Horizontal);
    vol->setRange(0, 200);
    vol->setValue(int((ch ? ch->volume() : mixer->masterVolume()) * 100));
    m_percent = new QLabel(QString("%1%").arg(vol->value()));
    m_percent->setMinimumWidth(40);
    row->addWidget(vol, 1);
    row->addWidget(m_percent);
    if (ch) {
        auto* mute = new QToolButton;
        mute->setText(tr("Muet"));
        mute->setCheckable(true);
        mute->setChecked(ch->muted());
        row->addWidget(mute);
        connect(mute, &QToolButton::toggled, this, [p = m_channel](bool on) { if (p) p->setMuted(on); });
    }
    lay->addLayout(row);
    connect(vol, &QSlider::valueChanged, this, [this](int v) {
        m_percent->setText(QString("%1%").arg(v));
        if (m_channel) m_channel->setVolume(v / 100.0f);
        else if (m_isMaster) m_mixer->setMasterVolume(v / 100.0f);
    });

    if (ch) {
        auto* sync = new QHBoxLayout;
        sync->addWidget(new QLabel(tr("Décalage audio")));
        auto* spin = new QSpinBox;
        spin->setRange(0, 5000);
        spin->setSingleStep(10);
        spin->setSuffix(" ms");
        spin->setValue(ch->syncOffsetMs());
        spin->setToolTip(tr("Retarde ce canal pour le resynchroniser avec la vidéo"));
        sync->addWidget(spin);
        sync->addStretch();
        lay->addLayout(sync);
        connect(spin, &QSpinBox::valueChanged, this, [p = m_channel](int v) { if (p) p->setSyncOffsetMs(v); });
    }
}

void ChannelStrip::updateLevels() {
    if (m_channel)
        m_bar->setLevel(m_channel->peakLeft(), m_channel->peakRight());
    else if (m_isMaster)
        m_bar->setLevel(m_mixer->masterPeakLeft(), m_mixer->masterPeakRight());
}

// ---------------- MixerPanel ----------------
MixerPanel::MixerPanel(AudioMixer* mixer, QWidget* parent) : QWidget(parent), m_mixer(mixer) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(4, 4, 4, 4);

    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    m_strips = new QWidget;
    new QVBoxLayout(m_strips);
    scroll->setWidget(m_strips);
    root->addWidget(scroll, 1);

    auto* bottom = new QHBoxLayout;
    auto* add = new QPushButton(tr("+ Entrée audio"));
    auto* monitor = new QCheckBox(tr("Écouter le mix"));
    bottom->addWidget(add);
    bottom->addWidget(monitor);
    bottom->addStretch();
    root->addLayout(bottom);

    connect(monitor, &QCheckBox::toggled, mixer, &AudioMixer::setMonitoring);
    connect(add, &QPushButton::clicked, this, [this, add] {
        QMenu menu;
        const auto devices = QMediaDevices::audioInputs();
        if (devices.isEmpty())
            menu.addAction(tr("Aucune entrée audio détectée"))->setEnabled(false);
        for (const QAudioDevice& d : devices)
            menu.addAction(d.description(), [this, d] { m_mixer->addInput(d, d.description()); });
        menu.addSeparator();
        menu.addAction(tr("Astuce : le son du bureau apparaît comme « Monitor of … » (Linux) "
                          "ou « Mixage stéréo » / câble virtuel (Windows)."))->setEnabled(false);
        menu.exec(add->mapToGlobal(QPoint(0, -menu.sizeHint().height())));
    });

    // Reconstruction différée : un canal peut être supprimé depuis sa propre tranche.
    connect(mixer, &AudioMixer::channelsChanged, this, &MixerPanel::rebuild, Qt::QueuedConnection);
    m_timer.setInterval(33);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        for (auto* s : m_strips->findChildren<ChannelStrip*>())
            s->updateLevels();
    });
    m_timer.start();
    rebuild();
}

void MixerPanel::rebuild() {
    auto* lay = static_cast<QVBoxLayout*>(m_strips->layout());
    while (QLayoutItem* it = lay->takeAt(0)) {
        if (it->widget())
            it->widget()->deleteLater();
        delete it;
    }
    for (AudioChannel* ch : m_mixer->channels())
        lay->addWidget(new ChannelStrip(m_mixer, ch));
    lay->addWidget(new ChannelStrip(m_mixer, nullptr));   // master
    lay->addStretch();
}
