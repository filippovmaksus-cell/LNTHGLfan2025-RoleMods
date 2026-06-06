#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include "ModManager.h"
#include "DllLoader.h"
#include "ApiService.h"
#include "ManageModsTab.h"
#include "BrowseModsTab.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // Runs initial checks (DLL directory scanning and validation)
    void runStartupChecks();

private slots:
    void onLaunchClicked();
    void onSetupClicked();
    void onClearSelectionClicked();
    void onCheckUpdatesClicked();
    
    // Refresh the status header stats: "X mods • Y sb3 files • Z Bytes • v1.0"
    void refreshStatsHeader();
    
    // Updates status when a mod is activated
    void onModActivated(const QString& modName);

private:
    void setupUi();

    ModManager* m_modManager;
    DllLoader* m_dllLoader;
    ApiService* m_apiService;

    // UI Widgets
    QLabel* m_statsLabel;
    QTabWidget* m_tabWidget;
    ManageModsTab* m_manageTab;
    BrowseModsTab* m_browseTab;

    // Buttons
    QPushButton* m_launchButton;
    QPushButton* m_setupButton;
    QPushButton* m_clearButton;
    QPushButton* m_updatesButton;

    // Tracker for active mod
    QString m_activeModName;
};

#endif // MAINWINDOW_H
