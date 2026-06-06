#ifndef MODCARD_H
#define MODCARD_H

#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include "ApiService.h"
#include "ModManager.h"

class ModCard : public QFrame {
    Q_OBJECT
public:
    // Constructor for online API mods
    explicit ModCard(const ApiMod& mod, QWidget *parent = nullptr);
    
    // Constructor for local mods
    explicit ModCard(const LocalMod& mod, QWidget *parent = nullptr);

    ~ModCard();

    void setSelected(bool selected);
    bool isSelected() const;

    QString getModId() const;
    QString getFileName() const;
    bool isLocal() const;

signals:
    void cardSelected(ModCard* card);
    void downloadClicked(const QString& modId);
    void infoClicked(const QString& modId);

protected:
    void mousePressEvent(QMouseEvent *event) override;

private:
    void setupUi();
    void setStats(int downloads, int likes, int views);

    QString m_modId;
    QString m_fileName;
    bool m_isLocal;
    bool m_selected;

    // UI elements
    QLabel* m_thumbnailLabel;
    QLabel* m_titleLabel;
    QLabel* m_submitterLabel;
    QLabel* m_statsLabel;
    QLabel* m_categoryLabel;
    QPushButton* m_infoButton;
    QPushButton* m_downloadButton;
};

#endif // MODCARD_H
