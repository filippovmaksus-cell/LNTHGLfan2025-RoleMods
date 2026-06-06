#ifndef MANAGEMODSTAB_H
#define MANAGEMODSTAB_H

#include <QWidget>
#include <QFrame>
#include <QLabel>
#include <QTextEdit>
#include <QScrollArea>
#include <QGridLayout>
#include "ModManager.h"
#include "ModCard.h"

class ManageModsTab : public QWidget {
    Q_OBJECT
public:
    explicit ManageModsTab(ModManager* modManager, QWidget *parent = nullptr);
    ~ManageModsTab();

    // Refreshes the local mod list from directory
    void refreshLocalMods();

    // Appends a formatted message to the console log at the bottom
    void appendLog(const QString& level, const QString& message);

    // Clears the selected mod (vanilla mode)
    void clearSelection();

signals:
    // Emitted when local stats need recalculating in MainWindow
    void statsUpdated();
    
    // Emitted when a mod is activated
    void modActivated(const QString& modName);

protected:
    // Drag-and-drop handling for .sb3 files
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void onCardSelected(ModCard* card);

private:
    void setupUi();
    void updateSidebar(const LocalMod& mod);
    void showDefaultSidebar();

    ModManager* m_modManager;
    QList<LocalMod> m_localMods;
    ModCard* m_selectedCard;

    // UI elements
    QFrame* m_dropZone;
    QLabel* m_dropZoneText;
    QScrollArea* m_scrollArea;
    QWidget* m_scrollContent;
    QGridLayout* m_gridLayout;

    // Sidebar elements
    QFrame* m_sidebar;
    QLabel* m_sidebarThumbnail;
    QLabel* m_sidebarName;
    QLabel* m_sidebarSubmitter;
    QLabel* m_sidebarCategory;
    QLabel* m_sidebarDescription;
    QLabel* m_sidebarHomePage;

    // Log Console
    QTextEdit* m_logConsole;
};

#endif // MANAGEMODSTAB_H
