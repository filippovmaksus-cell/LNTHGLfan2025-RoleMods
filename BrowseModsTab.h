#ifndef BROWSEMODSTAB_H
#define BROWSEMODSTAB_H

#include <QWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QGridLayout>
#include <QLabel>
#include "ApiService.h"
#include "ModManager.h"

class BrowseModsTab : public QWidget {
    Q_OBJECT
public:
    explicit BrowseModsTab(ModManager* modManager, ApiService* apiService, QWidget *parent = nullptr);
    ~BrowseModsTab();

    // Trigger load of mods
    void loadOnlineMods();

signals:
    // Emitted when download succeeds and local mod list should refresh
    void downloadCompleted();
    
    // Emitted to write messages onto the MainWindow/ManageTab console log
    void logMessageEmitted(const QString& level, const QString& message);

private slots:
    void onModsFetched(const QList<ApiMod>& mods, int totalCount, int currentPage);
    void onFetchError(const QString& error);
    void onSearchTriggered();
    void onCategoryChanged(int index);
    void onSortChanged(int index);
    void onPerPageChanged(int index);
    void onPageChanged(int index);
    void onPrevPage();
    void onNextPage();
    
    // Card interaction slots
    void onDownloadMod(const QString& modId);
    void onInfoMod(const QString& modId);

private:
    void setupUi();
    void updatePagination(int totalCount);

    ModManager* m_modManager;
    ApiService* m_apiService;
    QList<ApiMod> m_loadedMods;

    // Filters
    QComboBox* m_sortCombo;
    QComboBox* m_categoryCombo;
    QComboBox* m_subCategoryCombo;
    QLineEdit* m_searchEdit;
    QPushButton* m_searchButton;

    // Grid Layout Area
    QScrollArea* m_scrollArea;
    QWidget* m_scrollContent;
    QGridLayout* m_gridLayout;

    // Footer / Pagination
    QPushButton* m_prevPageButton;
    QLabel* m_pageLabel;
    QPushButton* m_nextPageButton;
    QComboBox* m_pageCombo;
    QPushButton* m_refreshButton;
    QComboBox* m_perPageCombo;

    // Pagination state
    int m_currentPage;
    int m_perPage;
    int m_totalCount;
    bool m_loading;
};

#endif // BROWSEMODSTAB_H
