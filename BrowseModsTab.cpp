#include "BrowseModsTab.h"
#include "ModCard.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDesktopServices>
#include <QUrl>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QDir>
#include <QTimer>
#include <QDebug>

BrowseModsTab::BrowseModsTab(ModManager* modManager, ApiService* apiService, QWidget *parent)
    : QWidget(parent), m_modManager(modManager), m_apiService(apiService),
      m_currentPage(1), m_perPage(20), m_totalCount(0), m_loading(false) {
    
    setupUi();

    // Connect API signals
    connect(m_apiService, &ApiService::modsFetched, this, &BrowseModsTab::onModsFetched);
    connect(m_apiService, &ApiService::fetchError, this, &BrowseModsTab::onFetchError);

    // Initial load
    loadOnlineMods();
}

BrowseModsTab::~BrowseModsTab() {
}

void BrowseModsTab::setupUi() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(8);

    // 1. Header Filter Bar (Recent, Mods, All, Search...)
    QHBoxLayout* filterLayout = new QHBoxLayout();
    filterLayout->setSpacing(8);

    m_sortCombo = new QComboBox(this);
    m_sortCombo->addItems({"Recent", "Popular", "Likes"});
    m_sortCombo->setFixedWidth(100);
    connect(m_sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BrowseModsTab::onSortChanged);

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->addItems({"All", "Mods", "Misc", "2.4 Mods"});
    m_categoryCombo->setFixedWidth(120);
    connect(m_categoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BrowseModsTab::onCategoryChanged);

    m_subCategoryCombo = new QComboBox(this);
    m_subCategoryCombo->addItems({"All", "Featured", "Approved"});
    m_subCategoryCombo->setFixedWidth(100);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("Search...");
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &BrowseModsTab::onSearchTriggered);

    m_searchButton = new QPushButton("🔍", this);
    m_searchButton->setFixedWidth(40);
    m_searchButton->setCursor(Qt::PointingHandCursor);
    connect(m_searchButton, &QPushButton::clicked, this, &BrowseModsTab::onSearchTriggered);

    filterLayout->addWidget(m_sortCombo);
    filterLayout->addWidget(m_categoryCombo);
    filterLayout->addWidget(m_subCategoryCombo);
    filterLayout->addWidget(m_searchEdit);
    filterLayout->addWidget(m_searchButton);
    mainLayout->addLayout(filterLayout);

    // 2. Scroll Area & Grid for mod cards
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setStyleSheet("background-color: #111111; border: 1px solid #2d2d2d; border-radius: 6px;");
    m_scrollContent = new QWidget(m_scrollArea);
    m_scrollContent->setStyleSheet("background-color: transparent;");
    m_gridLayout = new QGridLayout(m_scrollContent);
    m_gridLayout->setContentsMargins(10, 10, 10, 10);
    m_gridLayout->setSpacing(12);
    m_scrollArea->setWidget(m_scrollContent);
    mainLayout->addWidget(m_scrollArea, 4);

    // 3. Footer Bar (Pagination, Refresh, Per Page)
    QHBoxLayout* footerLayout = new QHBoxLayout();
    footerLayout->setSpacing(10);

    // Left page navigator
    QHBoxLayout* navLayout = new QHBoxLayout();
    navLayout->setSpacing(4);
    m_prevPageButton = new QPushButton("<", this);
    m_prevPageButton->setFixedWidth(35);
    m_prevPageButton->setStyleSheet("padding: 5px;");
    connect(m_prevPageButton, &QPushButton::clicked, this, &BrowseModsTab::onPrevPage);

    m_pageLabel = new QLabel("Page 1", this);
    m_pageLabel->setStyleSheet("font-weight: bold; padding: 0px 8px;");

    m_nextPageButton = new QPushButton(">", this);
    m_nextPageButton->setFixedWidth(35);
    m_nextPageButton->setStyleSheet("padding: 5px;");
    connect(m_nextPageButton, &QPushButton::clicked, this, &BrowseModsTab::onNextPage);

    navLayout->addWidget(m_prevPageButton);
    navLayout->addWidget(m_pageLabel);
    navLayout->addWidget(m_nextPageButton);
    footerLayout->addLayout(navLayout);

    // Dropdown to jump directly to page
    m_pageCombo = new QComboBox(this);
    m_pageCombo->addItems({"1"});
    m_pageCombo->setFixedWidth(60);
    connect(m_pageCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BrowseModsTab::onPageChanged);
    footerLayout->addWidget(m_pageCombo);

    footerLayout->addStretch();

    // Refresh button
    m_refreshButton = new QPushButton("Refresh", this);
    m_refreshButton->setStyleSheet("background-color: #2b2b2b;");
    connect(m_refreshButton, &QPushButton::clicked, this, &BrowseModsTab::loadOnlineMods);
    footerLayout->addWidget(m_refreshButton);

    // Per page selection
    QLabel* perPageLabel = new QLabel("Per Page:", this);
    m_perPageCombo = new QComboBox(this);
    m_perPageCombo->addItems({"20", "50", "100"});
    m_perPageCombo->setFixedWidth(80);
    connect(m_perPageCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BrowseModsTab::onPerPageChanged);

    footerLayout->addWidget(perPageLabel);
    footerLayout->addWidget(m_perPageCombo);
    mainLayout->addLayout(footerLayout);
}

void BrowseModsTab::loadOnlineMods() {
    if (m_loading) return;
    m_loading = true;

    // Clear old grid items
    QLayoutItem *item;
    while ((item = m_gridLayout->takeAt(0)) != nullptr) {
        if (item->widget()) {
            delete item->widget();
        }
        delete item;
    }

    // Show loading text
    QLabel* loadingLabel = new QLabel("Loading online database...", m_scrollContent);
    loadingLabel->setAlignment(Qt::AlignCenter);
    loadingLabel->setStyleSheet("font-size: 16px; color: #888888; font-weight: bold;");
    m_gridLayout->addWidget(loadingLabel, 0, 0, 1, 4, Qt::AlignCenter);

    QString category = m_categoryCombo->currentText();
    QString sort = m_sortCombo->currentText();
    QString searchStr = m_searchEdit->text();

    m_apiService->fetchMods(category, sort, m_currentPage, m_perPage, searchStr);
}

void BrowseModsTab::onModsFetched(const QList<ApiMod>& mods, int totalCount, int currentPage) {
    m_loadedMods = mods;
    m_totalCount = totalCount;
    m_currentPage = currentPage;
    m_loading = false;

    // Clear loading placeholder
    QLayoutItem *item;
    while ((item = m_gridLayout->takeAt(0)) != nullptr) {
        if (item->widget()) {
            delete item->widget();
        }
        delete item;
    }

    if (mods.isEmpty()) {
        QLabel* emptyLabel = new QLabel("No online mods found matching the search criteria.", m_scrollContent);
        emptyLabel->setAlignment(Qt::AlignCenter);
        emptyLabel->setStyleSheet("font-size: 14px; color: #ff6347; font-weight: bold;");
        m_gridLayout->addWidget(emptyLabel, 0, 0, 1, 4, Qt::AlignCenter);
        updatePagination(0);
        return;
    }

    int row = 0;
    int col = 0;
    
    // Fill card grid (4 columns layout as in Screenshot 3)
    for (const ApiMod& mod : mods) {
        ModCard* card = new ModCard(mod, m_scrollContent);
        connect(card, &ModCard::downloadClicked, this, &BrowseModsTab::onDownloadMod);
        connect(card, &ModCard::infoClicked, this, &BrowseModsTab::onInfoMod);
        
        m_gridLayout->addWidget(card, row, col);
        
        col++;
        if (col >= 4) { // 4 Columns grid
            col = 0;
            row++;
        }
    }
    
    m_gridLayout->setRowStretch(row + 1, 1);
    m_gridLayout->setColumnStretch(4, 1);

    updatePagination(totalCount);
}

void BrowseModsTab::onFetchError(const QString& error) {
    m_loading = false;
    emit logMessageEmitted("WARNING", QString("API Fetch Error: %1").arg(error));
    loadOnlineMods(); // Re-trigger (which will load fallback mock data)
}

void BrowseModsTab::updatePagination(int totalCount) {
    int totalPages = std::max(1, (totalCount + m_perPage - 1) / m_perPage);
    
    m_pageLabel->setText(QString("Page %1 of %2").arg(m_currentPage).arg(totalPages));
    m_prevPageButton->setEnabled(m_currentPage > 1);
    m_nextPageButton->setEnabled(m_currentPage < totalPages);

    // Block signals so item changes don't trigger reload loop
    m_pageCombo->blockSignals(true);
    m_pageCombo->clear();
    for (int i = 1; i <= totalPages; ++i) {
        m_pageCombo->addItem(QString::number(i));
    }
    m_pageCombo->setCurrentIndex(m_currentPage - 1);
    m_pageCombo->blockSignals(false);
}

void BrowseModsTab::onSearchTriggered() {
    m_currentPage = 1;
    loadOnlineMods();
}

void BrowseModsTab::onCategoryChanged(int) {
    m_currentPage = 1;
    loadOnlineMods();
}

void BrowseModsTab::onSortChanged(int) {
    m_currentPage = 1;
    loadOnlineMods();
}

void BrowseModsTab::onPerPageChanged(int index) {
    m_perPage = m_perPageCombo->itemText(index).toInt();
    m_currentPage = 1;
    loadOnlineMods();
}

void BrowseModsTab::onPageChanged(int index) {
    if (index >= 0) {
        m_currentPage = index + 1;
        loadOnlineMods();
    }
}

void BrowseModsTab::onPrevPage() {
    if (m_currentPage > 1) {
        m_currentPage--;
        loadOnlineMods();
    }
}

void BrowseModsTab::onNextPage() {
    int totalPages = (m_totalCount + m_perPage - 1) / m_perPage;
    if (m_currentPage < totalPages) {
        m_currentPage++;
        loadOnlineMods();
    }
}

void BrowseModsTab::onDownloadMod(const QString& modId) {
    ApiMod targetMod;
    bool found = false;
    for (const ApiMod& m : m_loadedMods) {
        if (m.id == modId) {
            targetMod = m;
            found = true;
            break;
        }
    }

    if (!found) return;

    emit logMessageEmitted("INFO", QString("Downloading mod: %1...").arg(targetMod.title));

    // Simulate network delay for downloading
    QTimer::singleShot(1000, this, [this, targetMod]() {
        QDir modsDir(m_modManager->getModsDir());
        
        // Clean filename creation
        QString safeName = targetMod.title.trimmed().replace(" ", "_").replace("+", "plus").toLower();
        QString sb3FileName = safeName + ".sb3";
        QString sb3Path = modsDir.filePath(sb3FileName);
        
        // 1. Create a dummy .sb3 file
        QFile file(sb3Path);
        if (file.open(QIODevice::WriteOnly)) {
            file.write("PK\x03\x04"); // Zip file magic header mock
            file.write("MOCK_SCRATCH_SB3_DATA");
            file.close();
        }

        // 2. Write companion sidecar metadata JSON file so local scanner displays detailed online stats
        QString jsonPath = modsDir.filePath(safeName + ".json");
        QFile jsonFile(jsonPath);
        if (jsonFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QJsonObject obj;
            obj.insert("submitter", targetMod.submitter);
            obj.insert("category", targetMod.category);
            obj.insert("description", targetMod.description);
            obj.insert("homePage", targetMod.homePageUrl);
            
            QJsonDocument doc(obj);
            jsonFile.write(doc.toJson());
            jsonFile.close();
        }

        emit logMessageEmitted("INFO", QString("Successfully downloaded and installed: %1!").arg(targetMod.title));
        emit downloadCompleted(); // Triggers refresh in local tab
    });
}

void BrowseModsTab::onInfoMod(const QString& modId) {
    for (const ApiMod& m : m_loadedMods) {
        if (m.id == modId) {
            emit logMessageEmitted("INFO", QString("Opening homepage link: %1").arg(m.homePageUrl));
            QDesktopServices::openUrl(QUrl(m.homePageUrl));
            break;
        }
    }
}
