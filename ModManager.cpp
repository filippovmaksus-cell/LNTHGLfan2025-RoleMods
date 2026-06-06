#include "ModManager.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QDebug>

ModManager::ModManager() 
    : m_rootPath("."), m_modCount(0), m_fileCount(0), m_totalBytes(0) {
}

ModManager::~ModManager() {
}

void ModManager::setRootPath(const QString& rootPath) {
    m_rootPath = rootPath;
}

QString ModManager::getModsDir() const {
    return QDir(m_rootPath).filePath("mods");
}

QString ModManager::getDllsDir() const {
    return QDir(m_rootPath).filePath("dlls");
}

QString ModManager::getAssetsDir() const {
    return QDir(m_rootPath).filePath("assets");
}

bool ModManager::loadConfig() {
    QFile file(QDir(m_rootPath).filePath("config.json"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) return false;

    QJsonObject obj = doc.object();
    m_gamePath = obj.value("gamePath").toString();
    m_activeMod = obj.value("activeMod").toString();
    return true;
}

bool ModManager::saveConfig() {
    QFile file(QDir(m_rootPath).filePath("config.json"));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QJsonObject obj;
    obj.insert("gamePath", m_gamePath);
    obj.insert("activeMod", m_activeMod);
    obj.insert("modsPath", "mods/");
    obj.insert("launchVanilla", m_activeMod.isEmpty());
    obj.insert("theme", "Dark");
    obj.insert("checkUpdatesOnStartup", true);

    QJsonDocument doc(obj);
    file.write(doc.toJson());
    file.close();
    return true;
}

QString ModManager::getGamePath() const {
    return m_gamePath;
}

void ModManager::setGamePath(const QString& path) {
    m_gamePath = path;
    saveConfig();
}

QString ModManager::getActiveMod() const {
    return m_activeMod;
}

bool ModManager::setActiveMod(const QString& modFileName) {
    m_activeMod = modFileName;
    saveConfig();

    // Handles the placement of .sb3 file into the game directory as project.sb3
    if (m_activeMod.isEmpty()) {
        clearActiveMod();
        return true;
    }

    QString sourcePath = QDir(getModsDir()).filePath(modFileName);
    if (!QFile::exists(sourcePath)) {
        return false;
    }

    QFileInfo gameFileInfo(m_gamePath);
    if (!gameFileInfo.exists()) {
        // We log success in configuring, even if the user has not setup a valid game path yet
        return true;
    }

    QString targetPath = gameFileInfo.absoluteDir().filePath("project.sb3");
    
    // Clean up existing project.sb3 first
    if (QFile::exists(targetPath)) {
        QFile::remove(targetPath);
    }

    // Copy mod file to target project.sb3 in game folder
    return QFile::copy(sourcePath, targetPath);
}

void ModManager::clearActiveMod() {
    m_activeMod = "";
    saveConfig();

    QFileInfo gameFileInfo(m_gamePath);
    if (gameFileInfo.exists()) {
        QString targetPath = gameFileInfo.absoluteDir().filePath("project.sb3");
        if (QFile::exists(targetPath)) {
            QFile::remove(targetPath);
        }
    }
}

QList<LocalMod> ModManager::scanMods() {
    QList<LocalMod> list;
    QDir dir(getModsDir());
    
    // Filter for files ending in .sb3
    QStringList filters;
    filters << "*.sb3";
    
    QFileInfoList fileList = dir.entryInfoList(filters, QDir::Files, QDir::Time);
    
    m_modCount = fileList.size();
    m_fileCount = fileList.size(); // Total sb3 files
    m_totalBytes = 0;

    for (const QFileInfo& info : fileList) {
        m_totalBytes += info.size();
        list.append(parseModMetadata(info.absoluteFilePath()));
    }

    return list;
}

bool ModManager::installMod(const QString& sourceFilePath, QString& errorMessage) {
    QFileInfo sourceInfo(sourceFilePath);
    if (!sourceInfo.exists()) {
        errorMessage = "Source file does not exist.";
        return false;
    }

    if (sourceInfo.suffix().toLower() != "sb3") {
        errorMessage = "Invalid mod file type. Only .sb3 files are supported.";
        return false;
    }

    QDir modsDir(getModsDir());
    QString targetPath = modsDir.filePath(sourceInfo.fileName());

    // If file already exists, delete it first to overwrite
    if (QFile::exists(targetPath)) {
        QFile::remove(targetPath);
    }

    if (!QFile::copy(sourceFilePath, targetPath)) {
        errorMessage = "Failed to copy mod file to the mods directory. Check folder permissions.";
        return false;
    }

    return true;
}

bool ModManager::launchGame(QStringList& logMessages) {
    if (m_gamePath.isEmpty()) {
        logMessages.append("[ERROR] Game path not set. Please click 'Setup' to select your game executable.");
        return false;
    }

    QFileInfo fileInfo(m_gamePath);
    if (!fileInfo.exists()) {
        logMessages.append(QString("[ERROR] Game executable not found at: %1").arg(m_gamePath));
        return false;
    }

    logMessages.append(QString("[INFO] Launching game executable: %1").arg(m_gamePath));
    if (!m_activeMod.isEmpty()) {
        logMessages.append(QString("[INFO] Running with active mod: %1").arg(m_activeMod));
    } else {
        logMessages.append("[INFO] Running Vanilla Game...");
    }

    // Launch the game in its working directory
    QString workingDir = fileInfo.absolutePath();
    bool started = QProcess::startDetached(m_gamePath, QStringList(), workingDir);
    
    if (started) {
        logMessages.append("[INFO] Game launched successfully!");
    } else {
        logMessages.append("[ERROR] Failed to start game process.");
    }
    
    return started;
}

int ModManager::getModCount() const {
    return m_modCount;
}

int ModManager::getFileCount() const {
    return m_fileCount;
}

qint64 ModManager::getTotalBytes() const {
    return m_totalBytes;
}

QString ModManager::formatSize(qint64 bytes) {
    if (bytes < 1024) return QString("%1 B").arg(bytes);
    double kb = bytes / 1024.0;
    if (kb < 1024) return QString("%1 KB").arg(QString::number(kb, 'f', 1));
    double mb = kb / 1024.0;
    if (mb < 1024) return QString("%1 MB").arg(QString::number(mb, 'f', 1));
    double gb = mb / 1024.0;
    return QString("%1 GB").arg(QString::number(gb, 'f', 1));
}

LocalMod ModManager::parseModMetadata(const QString& filePath) {
    QFileInfo info(filePath);
    LocalMod mod;
    mod.fileName = info.fileName();
    mod.name = info.completeBaseName().replace("_", " ").replace("-", " ");
    mod.sizeBytes = info.size();
    mod.lastModified = info.lastModified();
    
    // Load sidecar metadata file if exists (e.g. mymod.sb3 -> mymod.json)
    QString sidecarPath = info.absolutePath() + "/" + info.completeBaseName() + ".json";
    QFile sidecar(sidecarPath);
    if (sidecar.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QJsonDocument doc = QJsonDocument::fromJson(sidecar.readAll());
        if (!doc.isNull() && doc.isObject()) {
            QJsonObject obj = doc.object();
            mod.submitter = obj.value("submitter").toString();
            mod.category = obj.value("category").toString();
            mod.description = obj.value("description").toString();
            mod.homePage = obj.value("homePage").toString();
        }
        sidecar.close();
    }

    // Default fallbacks if sidecar metadata is absent
    if (mod.submitter.isEmpty()) mod.submitter = "Local User";
    if (mod.category.isEmpty()) {
        // Group logically based on name patterns
        if (filePath.contains("2.4")) mod.category = "2.4 Mods";
        else if (mod.name.contains("Misc") || mod.name.contains("test")) mod.category = "Misc";
        else mod.category = "Mods";
    }
    if (mod.description.isEmpty()) {
        mod.description = QString("User-installed SB3 project file. Size: %1.").arg(formatSize(mod.sizeBytes));
    }
    if (mod.homePage.isEmpty()) mod.homePage = "Local Mod File";

    return mod;
}
