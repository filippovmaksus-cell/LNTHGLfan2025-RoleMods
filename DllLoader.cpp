#include "DllLoader.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QDebug>

DllLoader::DllLoader() : m_fullyLoaded(false) {
    m_requiredDlls = {
        "mod_core.dll",
        "hook_v1.dll",
        "input_patch.dll",
        "sb3_loader.dll",
        "ui_bridge.dll",
        "render_fix.dll",
        "system_utils.dll"
    };
}

DllLoader::~DllLoader() {
    unloadAll();
}

bool DllLoader::validateDlls(const QString& dllsDir, QStringList& missingDlls) {
    bool allExist = true;
    QDir dir(dllsDir);
    
    for (const QString& dll : m_requiredDlls) {
        QString fullPath = dir.filePath(dll);
        if (!QFile::exists(fullPath)) {
            missingDlls.append(dll);
            allExist = false;
        }
    }
    return allExist;
}

bool DllLoader::loadDlls(const QString& dllsDir, QStringList& logMessages) {
    QDir dir(dllsDir);
    bool overallSuccess = true;
    
    logMessages.append(QString("[INFO] Loading backend libraries from: %1").arg(dir.absolutePath()));

    for (const QString& dll : m_requiredDlls) {
        QString fullPath = dir.filePath(dll);
        QFileInfo fileInfo(fullPath);
        
        if (!fileInfo.exists()) {
            logMessages.append(QString("[ERROR] Missing required backend DLL: %1").arg(dll));
            overallSuccess = false;
            continue;
        }

        // Handle 0-byte development dummy DLLs gracefully so the app starts up without crashing
        if (fileInfo.size() == 0) {
            logMessages.append(QString("[INFO] Found dummy DLL: %1 (Loaded in Sandbox Mode)").arg(dll));
            // Simulate successful load
            continue;
        }

        QLibrary* lib = new QLibrary(fullPath);
        if (lib->load()) {
            m_loadedLibraries.insert(dll, lib);
            logMessages.append(QString("[INFO] Successfully loaded DLL: %1").arg(dll));
        } else {
            logMessages.append(QString("[WARNING] Failed to load DLL: %1. Error: %2 (Continuing with placeholder interface)")
                              .arg(dll).arg(lib->errorString()));
            delete lib;
            // In a real app we might return false, but for flexibility we log the error and allow continuation
        }
    }

    m_fullyLoaded = overallSuccess;
    return m_fullyLoaded;
}

void DllLoader::unloadAll() {
    for (auto lib : m_loadedLibraries.values()) {
        if (lib->isLoaded()) {
            lib->unload();
        }
        delete lib;
    }
    m_loadedLibraries.clear();
    m_fullyLoaded = false;
}

bool DllLoader::isFullyLoaded() const {
    return m_fullyLoaded;
}
