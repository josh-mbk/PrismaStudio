#pragma once
#include "core/AppSettings.h"
#include "core/Compositor.h"
#include "core/Project.h"
#include "output/FfmpegOutput.h"
#include "plugin/PluginManager.h"
#include <QMainWindow>
#include <QMap>
#include <QTimer>

class PreviewWidget;
class QLabel;
class QListWidget;
class QMenu;
class QPushButton;
namespace prisma { class AudioMixer; }

class MainWindow : public QMainWindow, public prisma::PluginHost {
    Q_OBJECT
public:
    MainWindow();
    ~MainWindow() override;

    // PluginHost
    void addMenuAction(const QString& menu, const QString& text, std::function<void()> callback) override;
    void showMessage(const QString& title, const QString& text) override;

protected:
    void closeEvent(QCloseEvent* e) override;

private:
    // construction
    void buildMenus();
    void buildUi();
    void loadStartupProject();
    void ensureDefaultAudio();

    // scènes et calques
    void refreshScenes();
    void refreshItems(const QString& selectId = {});
    std::shared_ptr<prisma::SceneItem> currentItem() const;
    void addScene();
    void removeScene();
    void renameScene();
    void addSource(const QString& typeId);
    bool editProperties(const std::shared_ptr<prisma::SceneItem>& item);
    void editFilters(const std::shared_ptr<prisma::SceneItem>& item);
    void removeCurrentItem();
    void moveCurrentItem(bool up);
    void showItemMenu(const QPoint& pos);

    // projet
    void newProject();
    void openProject();
    bool saveProject(bool saveAs);
    QString autosavePath() const;

    // sorties
    prisma::FfmpegOutput::Config baseConfig() const;
    void toggleRecording();
    void toggleStreaming();
    void updateOutputUi();
    void openSettings(int tab = 0);
    void applySettings();

    void tick();

    prisma::AppSettings m_settings;
    prisma::AudioMixer* m_mixer = nullptr;
    prisma::Compositor m_compositor;
    prisma::PluginManager m_plugins;
    prisma::Project m_project;
    prisma::FfmpegOutput m_rec, m_stream;

    PreviewWidget* m_preview = nullptr;
    QListWidget *m_sceneList = nullptr, *m_itemList = nullptr;
    QPushButton *m_recBtn = nullptr, *m_streamBtn = nullptr, *m_settingsBtn = nullptr;
    QLabel* m_status = nullptr;
    QMenu* m_pluginsMenu = nullptr;
    QMap<QString, QMenu*> m_pluginMenus;
    QTimer m_timer;
    QString m_projectPath, m_lastRecordPath;
};
