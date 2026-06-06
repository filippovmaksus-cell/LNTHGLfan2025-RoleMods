#ifndef DLLLOADER_H
#define DLLLOADER_H

#include <QStringList>
#include <QMap>
#include <QLibrary>

class DllLoader {
public:
    DllLoader();
    ~DllLoader();

    // Validates that all 7 DLLs exist in the dlls/ directory
    bool validateDlls(const QString& dllsDir, QStringList& missingDlls);

    // Loads the DLLs (handles 0-byte mock dlls gracefully)
    bool loadDlls(const QString& dllsDir, QStringList& logMessages);

    // Unloads all loaded DLLs
    void unloadAll();

    // Checks if all DLLs are loaded successfully
    bool isFullyLoaded() const;

private:
    QStringList m_requiredDlls;
    QMap<QString, QLibrary*> m_loadedLibraries;
    bool m_fullyLoaded;
};

#endif // DLLLOADER_H
