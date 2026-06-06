#include "ManageModsTab.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDragEnterEvent>
#include <QMimeData>
#include <QUrl>
#include <QFileInfo>
#include <QDateTime>
#include <QDesktopServices>
#include <QStackedWidget>
#include <QDebug>
#include <QStyle>

ManageModsTab::ManageModsTab(ModManager* modManager, QWidget *parent)
    : QWidget(parent), m_modManager(modManager), m_selectedCard(nullptr) {
    
    setAcceptDrops(true);
    setupUi();
    showDefaultSidebar();
    
    // Log startup
    appendLog("INFO", "Launched LNTHGLfan2025 RoleMods Mod Manager v1.0!");
    appendLog("INFO", "Scanning local directories...");
    refreshLocalMods();
}

ManageModsTab::~ManageModsTab() {
}

void ManageModsTab::setupUi() {
    // Main vertical layout for the tab
    QVBoxLayout* tabLayout = new QVBoxLayout(this);
    tabLayout->setContentsMargins(10, 10, 10, 10);
    tabLayout->setSpacing(10);

    // Horizontal split for main content (Left: Mods/Drop-zone, Right: Sidebar)
    QHBoxLayout* upperLayout = new QHBoxLayout();
    upperLayout->setSpacing(10);

    // Left main panel (contains Drop-zone or Grid)
    QVBoxLayout* leftLayout = new QVBoxLayout();
    leftLayout->setSpacing(0);

    // Dropzone
    m_dropZone = new QFrame(this);
    m_dropZone->setObjectName("DropZone");
    m_dropZone->setMinimumWidth(500);
    m_dropZone->setMinimumHeight(300);
    QVBoxLayout* dropLayout = new QVBoxLayout(m_dropZone);
    m_dropZoneText = new QLabel("Drop .sb3 files here to install mod\nor use Browse Mods tab on top", m_dropZone);
    m_dropZoneText->setAlignment(Qt::AlignCenter);
    m_dropZoneText->setStyleSheet("font-size: 20px; font-weight: bold; color: #888888; line-height: 1.5;");
    dropLayout->addWidget(m_dropZoneText);
    leftLayout->addWidget(m_dropZone);

    // Scroll Area for local mod grid
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setStyleSheet("background-color: #111111; border: 1px solid #2d2d2d; border-radius: 6px;");
    m_scrollContent = new QWidget(m_scrollArea);
    m_scrollContent->setStyleSheet("background-color: transparent;");
    m_gridLayout = new QGridLayout(m_scrollContent);
    m_gridLayout->setContentsMargins(10, 10, 10, 10);
    m_gridLayout->setSpacing(10);
    m_scrollArea->setWidget(m_scrollContent);
    m_scrollArea->setVisible(false); // Hidden initially until mods are scanned
    leftLayout->addWidget(m_scrollArea);

    upperLayout->addLayout(leftLayout, 3);

    // Right Sidebar Panel
    m_sidebar = new QFrame(this);
    m_sidebar->setObjectName("SidebarPanel");
    m_sidebar->setFixedWidth(280);
    QVBoxLayout* sidebarLayout = new QVBoxLayout(m_sidebar);
    sidebarLayout->setContentsMargins(15, 15, 15, 15);
    sidebarLayout->setSpacing(12);

    // Sidebar Thumbnail
    m_sidebarThumbnail = new QLabel(m_sidebar);
    m_sidebarThumbnail->setFixedHeight(130);
    m_sidebarThumbnail->setStyleSheet("background-color: #0c0c0c; border: 1px solid #3d3d3d; border-radius: 4px;");
    m_sidebarThumbnail->setAlignment(Qt::AlignCenter);
    sidebarLayout->addWidget(m_sidebarThumbnail);

    // Sidebar Title
    m_sidebarName = new QLabel(m_sidebar);
    m_sidebarName->setStyleSheet("font-size: 16px; font-weight: bold; color: #ffffff;");
    m_sidebarName->setWordWrap(true);
    sidebarLayout->addWidget(m_sidebarName);

    // Sidebar Submitter
    m_sidebarSubmitter = new QLabel(m_sidebar);
    m_sidebarSubmitter->setStyleSheet("font-size: 12px; color: #888888;");
    sidebarLayout->addWidget(m_sidebarSubmitter);

    // Sidebar Category
    m_sidebarCategory = new QLabel(m_sidebar);
    m_sidebarCategory->setStyleSheet("font-size: 12px; color: #ff4500; font-weight: bold;");
    sidebarLayout->addWidget(m_sidebarCategory);

    // Sidebar Description
    m_sidebarDescription = new QLabel(m_sidebar);
    m_sidebarDescription->setStyleSheet("font-size: 12px; color: #bbbbbb;");
    m_sidebarDescription->setWordWrap(true);
    m_sidebarDescription->setAlignment(Qt::AlignTop);
    sidebarLayout->addWidget(m_sidebarDescription);

    // Sidebar Homepage
    m_sidebarHomePage = new QLabel(m_sidebar);
    m_sidebarHomePage->setStyleSheet("font-size: 11px; color: #007acc;");
    m_sidebarHomePage->setOpenExternalLinks(true);
    m_sidebarHomePage->setWordWrap(true);
    sidebarLayout->addWidget(m_sidebarHomePage);

    sidebarLayout->addStretch();
    upperLayout->addWidget(m_sidebar, 1);

    tabLayout->addLayout(upperLayout, 3);

    // Bottom Console Logs
    m_logConsole = new QTextEdit(this);
    m_logConsole->setObjectName("LogConsole");
    m_logConsole->setReadOnly(true);
    m_logConsole->setFixedHeight(120);
    tabLayout->addWidget(m_logConsole, 1);
}

void ManageModsTab::refreshLocalMods() {
    m_localMods = m_modManager->scanMods();
    emit statsUpdated();

    // Clear grid
    QLayoutItem *item;
    while ((item = m_gridLayout->takeAt(0)) != nullptr) {
        if (item->widget()) {
            delete item->widget();
        }
        delete item;
    }

    if (m_localMods.isEmpty()) {
        m_dropZone->setVisible(true);
        m_scrollArea->setVisible(false);
        m_selectedCard = nullptr;
        showDefaultSidebar();
        return;
    }

    m_dropZone->setVisible(false);
    m_scrollArea->setVisible(true);

    int row = 0;
    int col = 0;
    
    // Fill local mod grid
    for (const LocalMod& mod : m_localMods) {
        ModCard* card = new ModCard(mod, m_scrollContent);
        
        // Highlight if this is the active mod in config
        if (m_modManager->getActiveMod() == mod.fileName) {
            card->setSelected(true);
            m_selectedCard = card;
            updateSidebar(mod);
        }

        connect(card, &ModCard::cardSelected, this, &ManageModsTab::onCardSelected);
        m_gridLayout->addWidget(card, row, col);

        col++;
        if (col >= 2) { // 2 Columns in local grid layout
            col = 0;
            row++;
        }
    }
    m_gridLayout->setRowStretch(row + 1, 1);
    m_gridLayout->setColumnStretch(2, 1);
}

void ManageModsTab::onCardSelected(ModCard* card) {
    if (m_selectedCard) {
        m_selectedCard->setSelected(false);
    }

    m_selectedCard = card;
    m_selectedCard->setSelected(true);

    // Find mod info
    for (const LocalMod& mod : m_localMods) {
        if (mod.fileName == card->getFileName()) {
            updateSidebar(mod);
            m_modManager->setActiveMod(mod.fileName);
            appendLog("INFO", QString("Selected local mod: %1").arg(mod.name));
            emit modActivated(mod.name);
            break;
        }
    }
}

void ManageModsTab::clearSelection() {
    if (m_selectedCard) {
        m_selectedCard->setSelected(false);
        m_selectedCard = nullptr;
    }
    m_modManager->clearActiveMod();
    showDefaultSidebar();
    appendLog("INFO", "Selection cleared. Reverted to Vanilla game.");
    emit modActivated("");
}

void ManageModsTab::updateSidebar(const LocalMod& mod) {
    m_sidebarName->setText(mod.name);
    m_sidebarSubmitter->setText(QString("Submitter: %1").arg(mod.submitter));
    m_sidebarCategory->setText(QString("Category: %1").arg(mod.category));
    m_sidebarDescription->setText(QString("Description: %1").arg(mod.description));
    
    if (mod.homePage.contains("http")) {
        m_sidebarHomePage->setText(QString("Home Page: <a href='%1' style='color:#007acc; text-decoration:none;'>Link</a>").arg(mod.homePage));
    } else {
        m_sidebarHomePage->setText(QString("Source: %1").arg(mod.homePage));
    }

    QPixmap pixmap;
    if (QFile::exists("assets/logo.png")) {
        pixmap.load("assets/logo.png");
        m_sidebarThumbnail->setPixmap(pixmap.scaled(250, 130, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

void ManageModsTab::showDefaultSidebar() {
    m_sidebarName->setText("No Mod Selected");
    m_sidebarSubmitter->setText("Submitter: N/A");
    m_sidebarCategory->setText("Category: N/A");
    m_sidebarDescription->setText("No mod is currently selected. Pressing Launch will start vanilla LNTHGLfan2025 Roleplay. Start downloading mods in the Browse tab. Only one mod can be active at a time.");
    m_sidebarHomePage->setText("Home Page: N/A");

    QPixmap pixmap;
    if (QFileInfo::exists("assets/logo.png")) {
        pixmap.load("assets/logo.png");
        m_sidebarThumbnail->setPixmap(pixmap.scaled(250, 130, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        m_sidebarThumbnail->setText("LOGO");
    }
}

void ManageModsTab::appendLog(const QString& level, const QString& message) {
    QString timeStr = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    QString logLine = QString("[%1] [%2] %3").arg(timeStr).arg(level).arg(message);
    m_logConsole->append(logLine);
}

// Drag & Drop overrides
void ManageModsTab::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasUrls()) {
        bool hasSb3 = false;
        for (const QUrl& url : event->mimeData()->urls()) {
            if (QFileInfo(url.toLocalFile()).suffix().toLower() == "sb3") {
                hasSb3 = true;
                break;
            }
        }
        if (hasSb3) {
            m_dropZone->setProperty("dragActive", true);
            m_dropZone->style()->unpolish(m_dropZone);
            m_dropZone->style()->polish(m_dropZone);
            event->acceptProposedAction();
        }
    }
}

void ManageModsTab::dragLeaveEvent(QDragLeaveEvent *event) {
    m_dropZone->setProperty("dragActive", false);
    m_dropZone->style()->unpolish(m_dropZone);
    m_dropZone->style()->polish(m_dropZone);
    event->accept();
}

void ManageModsTab::dropEvent(QDropEvent *event) {
    m_dropZone->setProperty("dragActive", false);
    m_dropZone->style()->unpolish(m_dropZone);
    m_dropZone->style()->polish(m_dropZone);

    const QMimeData* mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        for (const QUrl& url : mimeData->urls()) {
            QString filePath = url.toLocalFile();
            QFileInfo fileInfo(filePath);
            if (fileInfo.suffix().toLower() == "sb3") {
                QString errorMsg;
                appendLog("INFO", QString("Attempting to install: %1...").arg(fileInfo.fileName()));
                if (m_modManager->installMod(filePath, errorMsg)) {
                    appendLog("INFO", QString("Successfully installed mod: %1").arg(fileInfo.fileName()));
                } else {
                    appendLog("ERROR", QString("Failed to install mod %1: %2").arg(fileInfo.fileName()).arg(errorMsg));
                }
            }
        }
        refreshLocalMods();
        event->acceptProposedAction();
    }
}
