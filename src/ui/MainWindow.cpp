#include "ui/MainWindow.h"
#include "audio/AudioMixer.h"
#include "core/Registry.h"
#include "ui/FiltersDialog.h"
#include "ui/MixerPanel.h"
#include "ui/PreviewWidget.h"
#include "ui/PropertiesDialog.h"
#include "ui/SettingsDialog.h"
#include <QApplication>
#include <QCloseEvent>
#include <QDateTime>
#include <QDir>
#include <QDockWidget>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMediaDevices>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QStatusBar>
#include <QVBoxLayout>
#include <cmath>

using namespace prisma;

namespace {
QString fmtTime(qint64 ms) {
    const qint64 s = ms / 1000;
    return QString("%1:%2:%3").arg(s / 3600, 2, 10, QChar('0')).arg(s / 60 % 60, 2, 10, QChar('0')).arg(s % 60, 2, 10, QChar('0'));
}
} // namespace

MainWindow::MainWindow() : m_plugins(this) {
    setWindowTitle("Prisma Studio");
    resize(1440, 880);

    m_settings = AppSettings::load();
    m_compositor.setSize({m_settings.canvasWidth, m_settings.canvasHeight});
    m_mixer = new AudioMixer(this);               // détruit après les scènes (enfant de la fenêtre)
    Source::setAudioMixer(m_mixer);

    buildMenus();
    buildUi();
    m_plugins.loadAll();                          // avant le chargement du projet : types de plugins disponibles
    loadStartupProject();
    ensureDefaultAudio();

    connect(m_mixer, &AudioMixer::audioReady, &m_rec, &FfmpegOutput::pushAudio);
    connect(m_mixer, &AudioMixer::audioReady, &m_stream, &FfmpegOutput::pushAudio);
    connect(&m_rec, &FfmpegOutput::started, this, &MainWindow::updateOutputUi);
    connect(&m_stream, &FfmpegOutput::started, this, &MainWindow::updateOutputUi);
    connect(&m_rec, &FfmpegOutput::finished, this, [this](bool ok, const QString& msg) {
        updateOutputUi();
        if (ok) statusBar()->showMessage(tr("Enregistrement terminé : %1").arg(m_lastRecordPath), 10000);
        else QMessageBox::warning(this, tr("Enregistrement"), msg);
    });
    connect(&m_stream, &FfmpegOutput::finished, this, [this](bool ok, const QString& msg) {
        updateOutputUi();
        if (ok) statusBar()->showMessage(tr("Diffusion terminée."), 10000);
        else QMessageBox::warning(this, tr("Diffusion"), msg);
    });

    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &MainWindow::tick);
    m_timer.start(1000 / qMax(1, m_settings.fps));
    updateOutputUi();
}

MainWindow::~MainWindow() = default;

// ======================= Construction =======================
void MainWindow::buildMenus() {
    QMenu* file = menuBar()->addMenu(tr("&Fichier"));
    file->addAction(tr("&Nouvelle collection"), QKeySequence::New, this, &MainWindow::newProject);
    file->addAction(tr("&Ouvrir…"), QKeySequence::Open, this, &MainWindow::openProject);
    file->addAction(tr("&Enregistrer"), QKeySequence::Save, this, [this] { saveProject(false); });
    file->addAction(tr("Enregistrer &sous…"), QKeySequence::SaveAs, this, [this] { saveProject(true); });
    file->addSeparator();
    file->addAction(tr("&Quitter"), QKeySequence::Quit, this, &QWidget::close);

    m_pluginsMenu = menuBar()->addMenu(tr("&Plugins"));
    m_pluginsMenu->addAction(tr("Plugins installés…"), this, [this] {
        QStringList lines;
        for (const auto& p : m_plugins.plugins())
            lines << (p.loaded ? QString("✔ %1 (%2) — %3").arg(p.name, p.version, p.id)
                               : QString("✘ %1 — %2").arg(p.name, p.error));
        if (lines.isEmpty())
            lines << tr("Aucun plugin trouvé.\nDossiers : %1").arg(PluginManager::defaultDirs().join("\n  "));
        QMessageBox::information(this, tr("Plugins"), lines.join('\n'));
    });
    m_pluginsMenu->addSeparator();

    QMenu* help = menuBar()->addMenu(tr("&Aide"));
    help->addAction(tr("À propos de Prisma Studio"), this, [this] {
        QMessageBox::about(this, tr("Prisma Studio"),
                           tr("<b>Prisma Studio %1</b><br>Studio de capture, de mixage et de diffusion.<br>"
                              "Fondateur et auteur : Josué Mumbuku Mpewa<br>Licence MIT.").arg(QApplication::applicationVersion()));
    });
}

void MainWindow::buildUi() {
    m_preview = new PreviewWidget;
    setCentralWidget(m_preview);
    connect(m_preview, &PreviewWidget::itemSelected, this, [this](std::shared_ptr<SceneItem> it) {
        QSignalBlocker b(m_itemList);
        m_itemList->setCurrentItem(nullptr);
        if (!it) return;
        for (int i = 0; i < m_itemList->count(); ++i)
            if (m_itemList->item(i)->data(Qt::UserRole).toString() == it->id())
                m_itemList->setCurrentRow(i);
    });

    auto makeDock = [this](const QString& title, QWidget* w, Qt::DockWidgetArea area) {
        auto* d = new QDockWidget(title, this);
        d->setObjectName(title);
        d->setWidget(w);
        addDockWidget(area, d);
        return d;
    };
    auto button = [](const QString& text, const QString& tip = {}) {
        auto* b = new QPushButton(text);
        b->setToolTip(tip);
        return b;
    };

    // --- Scènes ---
    auto* scenesBox = new QWidget;
    auto* sl = new QVBoxLayout(scenesBox);
    m_sceneList = new QListWidget;
    sl->addWidget(m_sceneList);
    auto* sb = new QHBoxLayout;
    auto* sAdd = button("+", tr("Ajouter une scène"));
    auto* sDel = button("−", tr("Supprimer la scène"));
    auto* sRen = button(tr("Renommer"));
    for (auto* b : {sAdd, sDel, sRen}) sb->addWidget(b);
    sl->addLayout(sb);
    makeDock(tr("Scènes"), scenesBox, Qt::LeftDockWidgetArea);
    connect(sAdd, &QPushButton::clicked, this, &MainWindow::addScene);
    connect(sDel, &QPushButton::clicked, this, &MainWindow::removeScene);
    connect(sRen, &QPushButton::clicked, this, &MainWindow::renameScene);
    connect(m_sceneList, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0 || row >= m_project.scenes.size()) return;
        m_project.current = row;
        m_preview->setScene(m_project.currentScene());
        refreshItems();
    });
    connect(m_sceneList, &QListWidget::itemDoubleClicked, this, [this] { renameScene(); });

    // --- Sources / calques ---
    auto* srcBox = new QWidget;
    auto* rl = new QVBoxLayout(srcBox);
    m_itemList = new QListWidget;
    m_itemList->setContextMenuPolicy(Qt::CustomContextMenu);
    rl->addWidget(m_itemList);
    auto* rb = new QHBoxLayout;
    auto* iAdd = button("+", tr("Ajouter une source"));
    auto* iDel = button("−", tr("Retirer la source"));
    auto* iUp = button("▲", tr("Vers l'avant-plan"));
    auto* iDown = button("▼", tr("Vers l'arrière-plan"));
    auto* iProps = button(tr("Propriétés"));
    auto* iFilters = button(tr("Filtres"));
    for (auto* b : {iAdd, iDel, iUp, iDown}) { b->setFixedWidth(34); rb->addWidget(b); }
    rb->addWidget(iProps);
    rb->addWidget(iFilters);
    rl->addLayout(rb);
    makeDock(tr("Sources"), srcBox, Qt::LeftDockWidgetArea);

    connect(iAdd, &QPushButton::clicked, this, [this, iAdd] {
        QMenu menu;
        for (const auto& t : Registry::instance().sourceTypes()) {
            const QString id = t.id;
            menu.addAction(t.name, [this, id] { addSource(id); });
        }
        menu.exec(iAdd->mapToGlobal(QPoint(0, iAdd->height())));
    });
    connect(iDel, &QPushButton::clicked, this, &MainWindow::removeCurrentItem);
    connect(iUp, &QPushButton::clicked, this, [this] { moveCurrentItem(true); });
    connect(iDown, &QPushButton::clicked, this, [this] { moveCurrentItem(false); });
    connect(iProps, &QPushButton::clicked, this, [this] { if (auto it = currentItem()) editProperties(it); });
    connect(iFilters, &QPushButton::clicked, this, [this] { if (auto it = currentItem()) editFilters(it); });
    connect(m_itemList, &QListWidget::itemDoubleClicked, this, [this] { if (auto it = currentItem()) editProperties(it); });
    connect(m_itemList, &QListWidget::customContextMenuRequested, this, &MainWindow::showItemMenu);
    connect(m_itemList, &QListWidget::currentItemChanged, this, [this] { m_preview->setSelected(currentItem()); });
    connect(m_itemList, &QListWidget::itemChanged, this, [this](QListWidgetItem* li) {
        if (Scene* s = m_project.currentScene())
            if (auto it = s->find(li->data(Qt::UserRole).toString()))
                it->visible = (li->checkState() == Qt::Checked);
    });
    auto* delShortcut = new QShortcut(QKeySequence(Qt::Key_Delete), m_itemList);
    delShortcut->setContext(Qt::WidgetShortcut);
    connect(delShortcut, &QShortcut::activated, this, [this] { removeCurrentItem(); });

    // --- Mixeur audio ---
    makeDock(tr("Mixeur audio"), new MixerPanel(m_mixer), Qt::BottomDockWidgetArea);

    // --- Contrôles ---
    auto* ctl = new QWidget;
    auto* cl = new QVBoxLayout(ctl);
    m_streamBtn = button(tr("Démarrer la diffusion"));
    m_recBtn = button(tr("Démarrer l'enregistrement"));
    m_settingsBtn = button(tr("Paramètres"));
    for (auto* b : {m_streamBtn, m_recBtn, m_settingsBtn}) { b->setMinimumHeight(36); cl->addWidget(b); }
    cl->addStretch();
    makeDock(tr("Contrôles"), ctl, Qt::RightDockWidgetArea);
    connect(m_streamBtn, &QPushButton::clicked, this, &MainWindow::toggleStreaming);
    connect(m_recBtn, &QPushButton::clicked, this, &MainWindow::toggleRecording);
    connect(m_settingsBtn, &QPushButton::clicked, this, [this] { openSettings(); });

    m_status = new QLabel;
    statusBar()->addPermanentWidget(m_status);
    resizeDocks({findChild<QDockWidget*>(tr("Mixeur audio"))}, {250}, Qt::Vertical);
}

void MainWindow::loadStartupProject() {
    QString err;
    if (!QFile::exists(autosavePath()) || !m_project.load(autosavePath(), m_mixer, &err))
        m_project.reset();
    refreshScenes();
}

void MainWindow::ensureDefaultAudio() {
    for (AudioChannel* ch : m_mixer->channels())
        if (ch->isDeviceInput())
            return;
    const QAudioDevice mic = QMediaDevices::defaultAudioInput();
    if (!mic.isNull())
        m_mixer->addInput(mic, tr("Micro"));
    for (const QAudioDevice& d : QMediaDevices::audioInputs()) {   // son du bureau (si exposé comme entrée)
        const QString n = d.description().toLower();
        if (n.contains("monitor") || n.contains("stereo mix") || n.contains("mixage") || n.contains("loopback")) {
            m_mixer->addInput(d, tr("Audio du bureau"));
            break;
        }
    }
}

// ======================= Scènes et calques =======================
void MainWindow::refreshScenes() {
    QSignalBlocker b(m_sceneList);
    m_sceneList->clear();
    for (const auto& s : m_project.scenes)
        m_sceneList->addItem(s->name);
    m_sceneList->setCurrentRow(m_project.current);
    m_preview->setScene(m_project.currentScene());
    refreshItems();
}

void MainWindow::refreshItems(const QString& selectId) {
    {
        QSignalBlocker b(m_itemList);
        m_itemList->clear();
        if (Scene* s = m_project.currentScene()) {
            for (int i = int(s->items.size()) - 1; i >= 0; --i) {   // avant-plan en haut
                const auto& it = s->items[i];
                auto* li = new QListWidgetItem(it->source()->name() + (it->locked ? tr("  [verrouillé]") : QString()), m_itemList);
                li->setData(Qt::UserRole, it->id());
                li->setFlags(li->flags() | Qt::ItemIsUserCheckable);
                li->setCheckState(it->visible ? Qt::Checked : Qt::Unchecked);
                if (it->id() == selectId)
                    m_itemList->setCurrentItem(li);
            }
        }
    }
    Scene* s = m_project.currentScene();
    m_preview->setSelected(s && !selectId.isEmpty() ? s->find(selectId) : nullptr);
}

std::shared_ptr<SceneItem> MainWindow::currentItem() const {
    Scene* s = m_project.currentScene();
    QListWidgetItem* li = m_itemList->currentItem();
    return (s && li) ? s->find(li->data(Qt::UserRole).toString()) : nullptr;
}

void MainWindow::addScene() {
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Nouvelle scène"), tr("Nom de la scène :"), QLineEdit::Normal,
                                               tr("Scène %1").arg(m_project.scenes.size() + 1), &ok);
    if (!ok || name.trimmed().isEmpty()) return;
    m_project.scenes.append(std::make_shared<Scene>(name.trimmed()));
    m_project.current = int(m_project.scenes.size()) - 1;
    refreshScenes();
}

void MainWindow::removeScene() {
    if (m_project.scenes.size() <= 1) {
        QMessageBox::information(this, tr("Scènes"), tr("Il doit rester au moins une scène."));
        return;
    }
    if (QMessageBox::question(this, tr("Supprimer"), tr("Supprimer la scène « %1 » ?").arg(m_project.currentScene()->name)) != QMessageBox::Yes)
        return;
    m_preview->setScene(nullptr);
    m_project.scenes.removeAt(m_project.current);
    m_project.current = qMin(m_project.current, int(m_project.scenes.size()) - 1);
    refreshScenes();
}

void MainWindow::renameScene() {
    Scene* s = m_project.currentScene();
    if (!s) return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Renommer"), tr("Nom :"), QLineEdit::Normal, s->name, &ok);
    if (ok && !name.trimmed().isEmpty()) {
        s->name = name.trimmed();
        refreshScenes();
    }
}

void MainWindow::addSource(const QString& typeId) {
    Scene* scene = m_project.currentScene();
    if (!scene) return;
    QString typeName;
    for (const auto& t : Registry::instance().sourceTypes())
        if (t.id == typeId) typeName = t.name;

    QString name = typeName;                               // nom unique dans la scène
    for (int n = 2;; ++n) {
        bool taken = false;
        for (const auto& it : scene->items) taken |= (it->source()->name() == name);
        if (!taken) break;
        name = QString("%1 %2").arg(typeName).arg(n);
    }
    auto source = Registry::instance().createSource(typeId, {}, name);
    if (!source) return;
    auto item = std::make_shared<SceneItem>(source);
    scene->add(item);
    refreshItems(item->id());
    if (!editProperties(item)) {                           // annulé : on retire le calque
        scene->remove(item->id());
        refreshItems();
    }
}

bool MainWindow::editProperties(const std::shared_ptr<SceneItem>& item) {
    auto src = item->source();
    PropertiesDialog dlg(tr("Propriétés — %1").arg(src->typeName()), src->propertyDefs(), src->props(), src->name(),
                         [src](const QString& name, const QVariantMap& values) {
                             if (!name.isEmpty()) src->setName(name);
                             src->setProps(values);
                         },
                         this);
    const bool ok = dlg.exec() == QDialog::Accepted;
    refreshItems(item->id());
    return ok;
}

void MainWindow::editFilters(const std::shared_ptr<SceneItem>& item) {
    FiltersDialog dlg(item, this);
    dlg.exec();
}

void MainWindow::removeCurrentItem() {
    auto it = currentItem();
    Scene* s = m_project.currentScene();
    if (!it || !s) return;
    s->remove(it->id());
    refreshItems();
}

void MainWindow::moveCurrentItem(bool up) {
    auto it = currentItem();
    Scene* s = m_project.currentScene();
    if (!it || !s) return;
    up ? s->moveUp(it->id()) : s->moveDown(it->id());
    refreshItems(it->id());
}

void MainWindow::showItemMenu(const QPoint& pos) {
    auto it = currentItem();
    if (!it) return;
    const QSize canvas = m_compositor.size();
    QMenu menu;
    menu.addAction(tr("Propriétés…"), this, [this, it] { editProperties(it); });
    menu.addAction(tr("Filtres…"), this, [this, it] { editFilters(it); });
    menu.addSeparator();
    menu.addAction(tr("Ajuster à l'écran"), this, [=] { it->fitToCanvas(canvas); });
    menu.addAction(tr("Étirer à l'écran"), this, [=] { it->stretchToCanvas(canvas); });
    menu.addAction(tr("Centrer"), this, [=] { it->centerOn(canvas); });
    menu.addAction(tr("Taille d'origine"), this, [=] { it->resetSize(); });
    menu.addAction(tr("Rotation +90°"), this, [=] { it->rotation = std::fmod(it->rotation + 90.0, 360.0); });
    auto* lock = menu.addAction(tr("Verrouiller"), this, [this, it](bool on) { it->locked = on; refreshItems(it->id()); });
    lock->setCheckable(true);
    lock->setChecked(it->locked);
    menu.addSeparator();
    menu.addAction(tr("Monter"), this, [this] { moveCurrentItem(true); });
    menu.addAction(tr("Descendre"), this, [this] { moveCurrentItem(false); });
    menu.addAction(tr("Supprimer"), this, &MainWindow::removeCurrentItem);
    menu.exec(m_itemList->mapToGlobal(pos));
}

// ======================= Projet =======================
QString MainWindow::autosavePath() const {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/autosave.json";
}

void MainWindow::newProject() {
    if (QMessageBox::question(this, tr("Nouvelle collection"), tr("Remplacer la collection actuelle par une collection vide ?")) != QMessageBox::Yes)
        return;
    m_preview->setScene(nullptr);
    m_project.reset();
    m_projectPath.clear();
    refreshScenes();
}

void MainWindow::openProject() {
    const QString path = QFileDialog::getOpenFileName(this, tr("Ouvrir une collection"), QString(), tr("Projet Prisma (*.json)"));
    if (path.isEmpty()) return;
    m_preview->setScene(nullptr);
    QString err;
    if (!m_project.load(path, m_mixer, &err)) {
        QMessageBox::warning(this, tr("Ouvrir"), err);
        m_project.reset();
    } else {
        m_projectPath = path;
    }
    refreshScenes();
}

bool MainWindow::saveProject(bool saveAs) {
    QString path = m_projectPath;
    if (saveAs || path.isEmpty()) {
        path = QFileDialog::getSaveFileName(this, tr("Enregistrer la collection"), "prisma-collection.json", tr("Projet Prisma (*.json)"));
        if (path.isEmpty()) return false;
    }
    QString err;
    if (!m_project.save(path, m_mixer, &err)) {
        QMessageBox::warning(this, tr("Enregistrer"), err);
        return false;
    }
    m_projectPath = path;
    statusBar()->showMessage(tr("Collection enregistrée : %1").arg(path), 5000);
    return true;
}

// ======================= Sorties =======================
FfmpegOutput::Config MainWindow::baseConfig() const {
    FfmpegOutput::Config c;
    c.ffmpegPath = m_settings.ffmpegPath;
    c.width = m_settings.canvasWidth;
    c.height = m_settings.canvasHeight;
    c.fps = m_settings.fps;
    c.videoBitrateKbps = m_settings.videoBitrateKbps;
    c.audioBitrateKbps = m_settings.audioBitrateKbps;
    c.encoder = m_settings.encoder;
    c.preset = m_settings.preset;
    return c;
}

void MainWindow::toggleRecording() {
    if (m_rec.isActive()) {
        m_rec.stop();
        updateOutputUi();
        return;
    }
    FfmpegOutput::Config c = baseConfig();
    const bool mp4 = m_settings.recordFormat == "mp4";
    c.format = mp4 ? "mp4" : "matroska";
    c.target = QDir(m_settings.recordDir).filePath(
        QString("PrismaStudio_%1.%2").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss"), mp4 ? "mp4" : "mkv"));
    QString err;
    if (!m_rec.start(c, &err)) {
        QMessageBox::warning(this, tr("Enregistrement"), err);
        return;
    }
    m_lastRecordPath = c.target;
    updateOutputUi();
}

void MainWindow::toggleStreaming() {
    if (m_stream.isActive()) {
        m_stream.stop();
        updateOutputUi();
        return;
    }
    const QString url = m_settings.streamUrl.trimmed();
    if (url.isEmpty()) {
        QMessageBox::information(this, tr("Diffusion"), tr("Renseignez d'abord l'URL du serveur dans Paramètres > Stream."));
        openSettings(2);
        return;
    }
    FfmpegOutput::Config c = baseConfig();
    c.lowLatency = true;
    if (url.startsWith("srt://")) {
        c.format = "mpegts";
        c.target = url;
    } else if (url.startsWith("rtmp://") || url.startsWith("rtmps://")) {
        c.format = "flv";
        c.target = m_settings.streamKey.isEmpty() ? url : (url.endsWith('/') ? url : url + "/") + m_settings.streamKey;
    } else {
        QMessageBox::warning(this, tr("Diffusion"), tr("Protocole non pris en charge. Utilisez rtmp://, rtmps:// ou srt://."));
        return;
    }
    QString err;
    if (!m_stream.start(c, &err)) {
        QMessageBox::warning(this, tr("Diffusion"), err);
        return;
    }
    updateOutputUi();
}

void MainWindow::updateOutputUi() {
    auto label = [](FfmpegOutput::State s, const QString& idle, const QString& live) {
        switch (s) {
        case FfmpegOutput::State::Idle: return idle;
        case FfmpegOutput::State::Starting: return QObject::tr("Démarrage…");
        case FfmpegOutput::State::Live: return live;
        case FfmpegOutput::State::Stopping: return QObject::tr("Finalisation…");
        }
        return idle;
    };
    m_recBtn->setText(label(m_rec.state(), tr("Démarrer l'enregistrement"), tr("Arrêter l'enregistrement")));
    m_streamBtn->setText(label(m_stream.state(), tr("Démarrer la diffusion"), tr("Arrêter la diffusion")));
    m_recBtn->setEnabled(m_rec.state() == FfmpegOutput::State::Idle || m_rec.state() == FfmpegOutput::State::Live);
    m_streamBtn->setEnabled(m_stream.state() == FfmpegOutput::State::Idle || m_stream.state() == FfmpegOutput::State::Live);
    m_settingsBtn->setEnabled(!m_rec.isActive() && !m_stream.isActive());   // la vidéo ne peut pas changer en cours de route
}

void MainWindow::openSettings(int tab) {
    SettingsDialog dlg(m_settings, m_rec.isActive() || m_stream.isActive(), tab, this);
    if (dlg.exec() != QDialog::Accepted) return;
    m_settings = dlg.result();
    m_settings.save();
    applySettings();
}

void MainWindow::applySettings() {
    m_compositor.setSize({m_settings.canvasWidth, m_settings.canvasHeight});
    m_timer.setInterval(1000 / qMax(1, m_settings.fps));
}

// ======================= Boucle de rendu =======================
void MainWindow::tick() {
    const QImage frame = m_compositor.render(m_project.currentScene());
    m_preview->setFrame(frame);
    m_rec.pushVideoFrame(frame);
    m_stream.pushVideoFrame(frame);

    QStringList st{tr("%1×%2 @ %3 fps").arg(m_settings.canvasWidth).arg(m_settings.canvasHeight).arg(m_settings.fps)};
    if (m_rec.state() == FfmpegOutput::State::Live)
        st << tr("● REC %1").arg(fmtTime(m_rec.elapsedMs()));
    if (m_stream.state() == FfmpegOutput::State::Live)
        st << tr("● LIVE %1").arg(fmtTime(m_stream.elapsedMs()));
    const int dropped = m_rec.droppedFrames() + m_stream.droppedFrames();
    if (dropped > 0)
        st << tr("images perdues : %1").arg(dropped);
    m_status->setText(st.join("   |   "));
}

// ======================= Plugins (PluginHost) =======================
void MainWindow::addMenuAction(const QString& menu, const QString& text, std::function<void()> callback) {
    QMenu*& m = m_pluginMenus[menu];
    if (!m)
        m = m_pluginsMenu->addMenu(menu);
    QAction* a = m->addAction(text);
    connect(a, &QAction::triggered, this, [callback] { callback(); });
}

void MainWindow::showMessage(const QString& title, const QString& text) {
    QMessageBox::information(this, title, text);
}

// ======================= Fermeture =======================
void MainWindow::closeEvent(QCloseEvent* e) {
    if ((m_rec.isActive() || m_stream.isActive()) &&
        QMessageBox::question(this, tr("Quitter"), tr("Un enregistrement ou une diffusion est en cours. Arrêter et quitter ?")) != QMessageBox::Yes) {
        e->ignore();
        return;
    }
    m_timer.stop();
    m_rec.stopBlocking();      // finalise proprement le fichier
    m_stream.stopBlocking();
    m_project.save(autosavePath(), m_mixer);
    m_settings.save();
    e->accept();
}
