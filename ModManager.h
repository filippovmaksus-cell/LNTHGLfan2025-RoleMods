#ifndef MODMANAGER_H
#define MODMANAGER_H

#include <QString>
#include <QStringList>
#include <QJsonObject>
#include <QDateTime>

struct LocalMod {
    QString fileName;       // e.g., "cool_mod.sb3"
    QString name;           // Human readable (usually filename without extension)
    qint64 sizeBytes;
    QDateTime lastModified;
    QString submitter;      // Extracted from metadata or placeholder
    QString category;       // "Mods", "Misc", or "2.4 Mods"
    QString description;
    QString homePage;
    QString thumbnailPath;  // Local path to thumbnail if cached
};

class ModManager {
public:
    ModManager();
    ~ModManager();

    // Directory settings
    void setRootPath(const QString& rootPath);
    QString getModsDir() const;
    QString getDllsDir() const;
    QString getAssetsDir() const;

    // Local configuration management
    bool loadConfig();
    bool saveConfig();
    QString getGamePath() const;
    void setGamePath(const QString& path);
    QString getActiveMod() const;
    bool setActiveMod(const QString& modFileName);
    void clearActiveMod();

    // Mod scanning & actions
    QList<LocalMod> scanMods();
    bool installMod(const QString& sourceFilePath, QString& errorMessage);
    bool launchGame(QStringList& logMessages);

    // Stats calculation
    int getModCount() const;
    int getFileCount() const;
    qint64 getTotalBytes() const;

    // Helper formatting
    static QString formatSize(qint64 bytes);

private:
    QString m_rootPath;
    QString m_gamePath;
    QString m_activeMod;
    
    int m_modCount;
    int m_fileCount;
    qint64 m_totalBytes;

    // Loads local JSON metadata for individual local mods if present (e.g. cool_mod.json)
    LocalMod parseModMetadata(const QString& filePath);
};

#endif // MODMANAGER_H
