#include "ModCard.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPixmap>
#include <QStyle>
#include <QMouseEvent>
#include <QFileInfo>
#include <QDebug>

ModCard::ModCard(const ApiMod& mod, QWidget *parent)
    : QFrame(parent), m_modId(mod.id), m_isLocal(false), m_selected(false) {
    
    setObjectName("ModCardFrame");
    setupUi();

    m_titleLabel->setText(mod.title);
    m_submitterLabel->setText(QString("by %1").arg(mod.submitter));
    m_categoryLabel->setText(mod.category);
    setStats(mod.downloads, mod.likes, mod.views);

    // Try loading local thumbnail if valid, otherwise fallback
    QPixmap pixmap;
    if (!mod.thumbnailUrl.isEmpty() && QFile::exists(mod.thumbnailUrl)) {
        pixmap.load(mod.thumbnailUrl);
    } else if (QFile::exists("assets/logo.png")) {
        pixmap.load("assets/logo.png");
    }

    if (!pixmap.isNull()) {
        m_thumbnailLabel->setPixmap(pixmap.scaled(220, 110, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
    }

    connect(m_infoButton, &QPushButton::clicked, this, [this]() {
        emit infoClicked(m_modId);
    });

    connect(m_downloadButton, &QPushButton::clicked, this, [this]() {
        emit downloadClicked(m_modId);
    });
}

ModCard::ModCard(const LocalMod& mod, QWidget *parent)
    : QFrame(parent), m_fileName(mod.fileName), m_isLocal(true), m_selected(false) {
    
    setObjectName("ModCardFrame");
    setupUi();

    // Local cards do not show download button
    m_downloadButton->setVisible(false);
    m_infoButton->setText("Select Mod");

    m_titleLabel->setText(mod.name);
    m_submitterLabel->setText(QString("by %1").arg(mod.submitter));
    m_categoryLabel->setText(mod.category);
    
    // Local mods do not have download stats in the same format, so show size
    m_statsLabel->setText(QString("Size: %1").arg(ModManager::formatSize(mod.sizeBytes)));

    QPixmap pixmap;
    if (QFile::exists("assets/logo.png")) {
        pixmap.load("assets/logo.png");
        m_thumbnailLabel->setPixmap(pixmap.scaled(220, 110, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
    }

    connect(m_infoButton, &QPushButton::clicked, this, [this]() {
        emit cardSelected(this);
    });
}

ModCard::~ModCard() {
}

void ModCard::setupUi() {
    setFixedWidth(240);
    setFixedHeight(230);
    setCursor(Qt::PointingHandCursor);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(6);

    // Thumbnail Label
    m_thumbnailLabel = new QLabel(this);
    m_thumbnailLabel->setFixedHeight(110);
    m_thumbnailLabel->setAlignment(Qt::AlignCenter);
    m_thumbnailLabel->setStyleSheet("background-color: #0c0c0c; border-radius: 4px; overflow: hidden;");
    mainLayout->addWidget(m_thumbnailLabel);

    // Title
    m_titleLabel = new QLabel(this);
    m_titleLabel->setStyleSheet("font-weight: bold; font-size: 14px; color: #ffffff;");
    m_titleLabel->setWordWrap(false);
    mainLayout->addWidget(m_titleLabel);

    // Submitter
    m_submitterLabel = new QLabel(this);
    m_submitterLabel->setStyleSheet("color: #888888; font-size: 11px;");
    mainLayout->addWidget(m_submitterLabel);

    // Row containing Category & Stats
    QHBoxLayout* metaLayout = new QHBoxLayout();
    metaLayout->setSpacing(4);

    m_categoryLabel = new QLabel(this);
    m_categoryLabel->setStyleSheet("color: #ff4500; font-size: 11px; font-weight: bold;");
    
    m_statsLabel = new QLabel(this);
    m_statsLabel->setStyleSheet("color: #aaaaaa; font-size: 11px;");
    m_statsLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    metaLayout->addWidget(m_categoryLabel);
    metaLayout->addStretch();
    metaLayout->addWidget(m_statsLabel);
    mainLayout->addLayout(metaLayout);

    // Action buttons row
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(6);

    m_infoButton = new QPushButton("More Info", this);
    m_infoButton->setStyleSheet("font-size: 11px; padding: 4px 8px; background-color: #2b2b2b;");
    
    m_downloadButton = new QPushButton("Download", this);
    m_downloadButton->setStyleSheet("font-size: 11px; padding: 4px 8px; background-color: #ff4500; border-color: #cc3700;");

    buttonLayout->addWidget(m_infoButton);
    buttonLayout->addWidget(m_downloadButton);
    mainLayout->addLayout(buttonLayout);
}

void ModCard::setStats(int downloads, int likes, int views) {
    auto formatNumber = [](int num) -> QString {
        if (num >= 1000) {
            return QString::number(num / 1000.0, 'f', 1) + "K";
        }
        return QString::number(num);
    };

    // Displays stats in the format "↓ 1.2K  ♥ 342  👁 24.3K"
    m_statsLabel->setText(QString("↓ %1  ♥ %2  👁 %3")
                          .arg(formatNumber(downloads))
                          .arg(formatNumber(likes))
                          .arg(formatNumber(views)));
}

void ModCard::setSelected(bool selected) {
    m_selected = selected;
    setProperty("selected", selected);
    style()->unpolish(this);
    style()->polish(this);
}

bool ModCard::isSelected() const {
    return m_selected;
}

QString ModCard::getModId() const {
    return m_modId;
}

QString ModCard::getFileName() const {
    return m_fileName;
}

bool ModCard::isLocal() const {
    return m_isLocal;
}

void ModCard::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        emit cardSelected(this);
    }
    QFrame::mousePressEvent(event);
}
