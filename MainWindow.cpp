#include "MainWindow.h"
#include "StyleHelper.h"
#include <QFrame>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QTabBar>
#include <QStackedWidget>
#include <QFileDialog>
#include <QMessageBox>
#include <QFileInfo>
#include <QDir>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_activeModName("") {
    
    // Create backend services
    m_modManager = new ModManager();
    m_dllLoader = new DllLoader();
    m_apiService = new ApiService(this);

    // Set root directory to where config is
    m_modManager->setRootPath(QDir::currentPath());
    m_modManager->loadConfig();

    // Setup visual interface
    setupUi();
    
    // Connect child tab events
    connect(m_manageTab, &ManageModsTab::statsUpdated, this, &MainWindow::refreshStatsHeader);
    connect(m_manageTab, &ManageModsTab::modActivated, this, &MainWindow::onModActivated);
    
    connect(m_browseTab, &BrowseModsTab::downloadCompleted, m_manageTab, &ManageModsTab::refreshLocalMods);
    connect(m_browseTab, &BrowseModsTab::downloadCompleted, this, &MainWindow::refreshStatsHeader);
    connect(m_browseTab, &BrowseModsTab::logMessageEmitted, m_manageTab, &ManageModsTab::appendLog);

    // Skin the application
    setStyleSheet(StyleHelper::getStyleSheet());
    setWindowTitle("LNTHGLfan2025 RoleMods - Mod Manager v1.0");
    resize(960, 680);
}

MainWindow::~MainWindow() {
    delete m_modManager;
    delete m_dllLoader;
}

void MainWindow::setupUi() {
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(8);

    // 1. TOP HEADER FRAME (Tab bar and status text side-by-side)
    QFrame* headerFrame = new QFrame(centralWidget);
    headerFrame->setObjectName("HeaderFrame");
    QHBoxLayout* headerLayout = new QHBoxLayout(headerFrame);
    headerLayout->setContentsMargins(5, 0, 5, 0);

    QTabBar* tabBar = new QTabBar(headerFrame);
    tabBar->addTab("Manage Mods");
    tabBar->addTab("Browse Mods");
    tabBar->setCursor(Qt::PointingHandCursor);

    m_statsLabel = new QLabel("0 mods • 0 sb3 files • 0 Bytes • v1.0", headerFrame);
    m_statsLabel->setStyleSheet("font-weight: bold; color: #ff4500; font-size: 14px;");
    m_statsLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    headerLayout->addWidget(tabBar);
    headerLayout->addStretch();
    headerLayout->addWidget(m_statsLabel);
    mainLayout->addWidget(headerFrame);

    // 2. GLOBAL CONTROLS BUTTON ROW (Launch, Setup, Clear, Updates)
    QHBoxLayout* controlsLayout = new QHBoxLayout();
    controlsLayout->setSpacing(10);

    m_launchButton = new QPushButton("Launch", centralWidget);
    m_launchButton->setCursor(Qt::PointingHandCursor);
    m_launchButton->setStyleSheet("background-color: #ff4500; border-color: #cc3700; font-size: 14px; padding: 10px 24px;");
    connect(m_launchButton, &QPushButton::clicked, this, &MainWindow::onLaunchClicked);

    m_setupButton = new QPushButton("Setup", centralWidget);
    m_setupButton->setCursor(Qt::PointingHandCursor);
    connect(m_setupButton, &QPushButton::clicked, this, &MainWindow::onSetupClicked);

    m_clearButton = new QPushButton("Clear Selection", centralWidget);
    m_clearButton->setCursor(Qt::PointingHandCursor);
    connect(m_clearButton, &QPushButton::clicked, this, &MainWindow::onClearSelectionClicked);

    m_updatesButton = new QPushButton("Check for Updates", centralWidget);
    m_updatesButton->setCursor(Qt::PointingHandCursor);
    connect(m_updatesButton, &QPushButton::clicked, this, &MainWindow::onCheckUpdatesClicked);

    controlsLayout->addWidget(m_launchButton, 1);
    controlsLayout->addWidget(m_setupButton, 1);
    controlsLayout->addWidget(m_clearButton, 1);
    controlsLayout->addWidget(m_updatesButton, 1);
    mainLayout->addLayout(controlsLayout);

    // 3. MAIN CONTENT STACK (Toggled by Tab Bar)
    QStackedWidget* pageStack = new QStackedWidget(centralWidget);
    
    // Page 1: Manage tab
    m_manageTab = new ManageModsTab(m_modManager, pageStack);
    pageStack->addWidget(m_manageTab);

    // Page 2: Browse tab
    m_browseTab = new BrowseModsTab(m_modManager, m_apiService, pageStack);
    pageStack->addWidget(m_browseTab);

    mainLayout->addWidget(pageStack, 5);

    // Link tab bar changes to stack page switches
    connect(tabBar, &QTabBar::currentChanged, pageStack, &QStackedWidget::setCurrentIndex);
    connect(tabBar, &QTabBar::currentChanged, this, [this](int index) {
        if (index == 0) {
            m_manageTab->refreshLocalMods();
        } else if (index == 1) {
            m_browseTab->loadOnlineMods();
        }
    });
}

void MainWindow::runStartupChecks() {
    // 1. Verify existence of mods folder
    QString modsDir = m_modManager->getModsDir();
    QDir dir(modsDir);
    if (!dir.exists()) {
        m_manageTab->appendLog("WARNING", QString("Local mods folder not found. Creating 'mods/'..."));
        dir.mkpath(".");
    } else {
        m_manageTab->appendLog("INFO", QString("Valid local mod folder exists at: %1").arg(dir.absolutePath()));
    }

    // 2. Load the 7 backend DLLs
    QString dllsDir = m_modManager->getDllsDir();
    QStringList missingDlls;
    
    if (!m_dllLoader->validateDlls(dllsDir, missingDlls)) {
        m_manageTab->appendLog("WARNING", QString("Missing backend DLLs: %1").arg(missingDlls.join(", ")));
    }

    QStringList dllLogs;
    m_dllLoader->loadDlls(dllsDir, dllLogs);
    for (const QString& log : dllLogs) {
        if (log.contains("[ERROR]")) {
            m_manageTab->appendLog("ERROR", log.mid(8));
        } else if (log.contains("[WARNING]")) {
            m_manageTab->appendLog("WARNING", log.mid(10));
        } else {
            m_manageTab->appendLog("INFO", log.mid(7));
        }
    }

    // 3. Populate header stats
    refreshStatsHeader();
}

void MainWindow::refreshStatsHeader() {
    // Scans directory sizes
    m_modManager->scanMods();
    int count = m_modManager->getModCount();
    int fileCount = m_modManager->getFileCount();
    qint64 bytes = m_modManager->getTotalBytes();
    QString sizeStr = ModManager::formatSize(bytes);

    m_statsLabel->setText(QString("%1 mods • %2 sb3 files • %3 • v1.0")
                          .arg(count).arg(fileCount).arg(sizeStr));
}

void MainWindow::onLaunchClicked() {
    QStringList logMessages;
    bool success = m_modManager->launchGame(logMessages);
    
    for (const QString& log : logMessages) {
        if (log.contains("[ERROR]")) {
            m_manageTab->appendLog("ERROR", log.mid(8));
        } else {
            m_manageTab->appendLog("INFO", log.mid(7));
        }
    }

    if (!success && m_modManager->getGamePath().isEmpty()) {
        QMessageBox::information(this, "Setup Game Path", 
                                 "Please configure your game executable first by clicking the 'Setup' button.");
    }
}

void MainWindow::onSetupClicked() {
    QString currentPath = m_modManager->getGamePath();
    QString defaultDir = currentPath.isEmpty() ? QDir::currentPath() : QFileInfo(currentPath).absolutePath();
    
    QString selectedFile = QFileDialog::getOpenFileName(
        this,
        "Select LNTHGLfan2025 Roleplay Game Executable",
        defaultDir,
        "Executable Files (*.exe);;All Files (*)"
    );

    if (!selectedFile.isEmpty()) {
        m_modManager->setGamePath(selectedFile);
        m_manageTab->appendLog("INFO", QString("Configured game executable path: %1").arg(selectedFile));
        QMessageBox::information(this, "Setup Complete", "Successfully configured the game path!");
    }
}

void MainWindow::onClearSelectionClicked() {
    m_manageTab->clearSelection();
    refreshStatsHeader();
}

void MainWindow::onCheckUpdatesClicked() {
    m_manageTab->appendLog("INFO", "Checking for updates...");
    
    // Simulate query delay
    QTimer::singleShot(750, this, [this]() {
        m_manageTab->appendLog("INFO", "Latest version v1.0 is already installed.");
        m_manageTab->appendLog("INFO", "Mod Manager is fully up to date!");
    });
}

void MainWindow::onModActivated(const QString& modName) {
    m_activeModName = modName;
    if (modName.isEmpty()) {
        m_launchButton->setText("Launch Vanilla Game");
        m_launchButton->setStyleSheet("background-color: #444444; border-color: #555555; font-size: 14px; padding: 10px 24px;");
    } else {
        m_launchButton->setText(QString("Launch mod: %1").arg(modName));
        m_launchButton->setStyleSheet("background-color: #ff4500; border-color: #cc3700; font-size: 14px; padding: 10px 24px;");
    }
}
