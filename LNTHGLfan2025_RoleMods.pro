QT += core gui widgets network

CONFIG += c++17

TARGET = LNTHGLfan2025_RoleMods
TEMPLATE = app

# Output build binary to /bin folder as required
DESTDIR = $$PWD/bin

# Source Files
SOURCES += \
    main.cpp \
    MainWindow.cpp \
    ManageModsTab.cpp \
    BrowseModsTab.cpp \
    ModCard.cpp \
    ModManager.cpp \
    DllLoader.cpp \
    ApiService.cpp

# Header Files
HEADERS += \
    MainWindow.h \
    ManageModsTab.h \
    BrowseModsTab.h \
    ModCard.h \
    ModManager.h \
    DllLoader.h \
    ApiService.h \
    StyleHelper.h
