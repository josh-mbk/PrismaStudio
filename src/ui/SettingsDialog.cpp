#include "ui/SettingsDialog.h"
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>

static QWidget* withBrowse(QLineEdit* edit, bool dir, QWidget* parent) {
    auto* w = new QWidget;
    auto* l = new QHBoxLayout(w);
    l->setContentsMargins(0, 0, 0, 0);
    auto* b = new QPushButton("…");
    b->setFixedWidth(32);
    l->addWidget(edit, 1);
    l->addWidget(b);
    QObject::connect(b, &QPushButton::clicked, parent, [=] {
        const QString p = dir ? QFileDialog::getExistingDirectory(parent, QString(), edit->text())
                              : QFileDialog::getOpenFileName(parent, QString(), edit->text());
        if (!p.isEmpty())
            edit->setText(p);
    });
    return w;
}

SettingsDialog::SettingsDialog(const prisma::AppSettings& s, bool videoLocked, int tab, QWidget* parent)
    : QDialog(parent), m_s(s) {
    setWindowTitle(tr("Paramètres"));
    setMinimumWidth(520);
    auto* root = new QVBoxLayout(this);
    auto* tabs = new QTabWidget;
    root->addWidget(tabs);

    // --- Vidéo ---
    auto* video = new QWidget;
    auto* vf = new QFormLayout(video);
    m_res = new QComboBox;
    for (QSize sz : {QSize(1280, 720), QSize(1920, 1080), QSize(2560, 1440), QSize(3840, 2160)})
        m_res->addItem(QString("%1 × %2").arg(sz.width()).arg(sz.height()), sz);
    int ri = m_res->findData(QSize(s.canvasWidth, s.canvasHeight));
    if (ri < 0) {
        m_res->addItem(QString("%1 × %2").arg(s.canvasWidth).arg(s.canvasHeight), QSize(s.canvasWidth, s.canvasHeight));
        ri = m_res->count() - 1;
    }
    m_res->setCurrentIndex(ri);
    m_fps = new QComboBox;
    for (int f : {24, 25, 30, 50, 60})
        m_fps->addItem(QString::number(f) + " fps", f);
    m_fps->setCurrentIndex(qMax(0, m_fps->findData(s.fps)));
    vf->addRow(tr("Résolution du canevas"), m_res);
    vf->addRow(tr("Images par seconde"), m_fps);
    if (videoLocked) {
        m_res->setEnabled(false);
        m_fps->setEnabled(false);
        vf->addRow(new QLabel(tr("<i>Arrêtez l'enregistrement et le stream pour modifier la vidéo.</i>")));
    }
    tabs->addTab(video, tr("Vidéo"));

    // --- Sortie ---
    auto* out = new QWidget;
    auto* of = new QFormLayout(out);
    m_encoder = new QComboBox;
    m_encoder->addItems({"libx264", "h264_nvenc", "h264_qsv", "h264_amf", "h264_videotoolbox"});
    m_encoder->setCurrentText(s.encoder);
    m_preset = new QComboBox;
    m_preset->addItems({"ultrafast", "superfast", "veryfast", "faster", "fast", "medium"});
    m_preset->setCurrentText(s.preset);
    m_vbr = new QSpinBox; m_vbr->setRange(500, 100000); m_vbr->setSuffix(" kb/s"); m_vbr->setValue(s.videoBitrateKbps);
    m_abr = new QSpinBox; m_abr->setRange(64, 512); m_abr->setSuffix(" kb/s"); m_abr->setValue(s.audioBitrateKbps);
    m_format = new QComboBox;
    m_format->addItem("MKV (recommandé)", "mkv");
    m_format->addItem("MP4", "mp4");
    m_format->setCurrentIndex(s.recordFormat == "mp4" ? 1 : 0);
    m_dir = new QLineEdit(s.recordDir);
    m_ffmpeg = new QLineEdit(s.ffmpegPath);
    m_ffmpeg->setPlaceholderText(tr("Détection automatique (PATH)"));
    of->addRow(tr("Encodeur vidéo"), m_encoder);
    of->addRow(tr("Preset x264"), m_preset);
    of->addRow(tr("Débit vidéo"), m_vbr);
    of->addRow(tr("Débit audio"), m_abr);
    of->addRow(tr("Format d'enregistrement"), m_format);
    of->addRow(tr("Dossier d'enregistrement"), withBrowse(m_dir, true, this));
    of->addRow(tr("Exécutable ffmpeg"), withBrowse(m_ffmpeg, false, this));
    tabs->addTab(out, tr("Sortie"));

    // --- Stream ---
    auto* st = new QWidget;
    auto* sf = new QFormLayout(st);
    m_url = new QLineEdit(s.streamUrl);
    m_url->setPlaceholderText("rtmp://live.twitch.tv/app   ou   srt://hote:9000?streamid=...");
    m_key = new QLineEdit(s.streamKey);
    m_key->setEchoMode(QLineEdit::Password);
    sf->addRow(tr("URL du serveur"), m_url);
    sf->addRow(tr("Clé de stream"), m_key);
    auto* hint = new QLabel(tr("<i>RTMP / RTMPS : la clé est ajoutée à l'URL. SRT : mettez tout dans l'URL "
                               "(la clé est ignorée). Aucun mot de passe n'est chiffré sur disque.</i>"));
    hint->setWordWrap(true);
    sf->addRow(hint);
    tabs->addTab(st, tr("Stream"));
    tabs->setCurrentIndex(tab);

    auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    root->addWidget(box);
    connect(box, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

prisma::AppSettings SettingsDialog::result() const {
    prisma::AppSettings s = m_s;
    const QSize sz = m_res->currentData().toSize();
    s.canvasWidth = sz.width() & ~1;     // dimensions paires exigées par yuv420p
    s.canvasHeight = sz.height() & ~1;
    s.fps = m_fps->currentData().toInt();
    s.encoder = m_encoder->currentText();
    s.preset = m_preset->currentText();
    s.videoBitrateKbps = m_vbr->value();
    s.audioBitrateKbps = m_abr->value();
    s.recordFormat = m_format->currentData().toString();
    s.recordDir = m_dir->text();
    s.ffmpegPath = m_ffmpeg->text().trimmed();
    s.streamUrl = m_url->text().trimmed();
    s.streamKey = m_key->text().trimmed();
    return s;
}
