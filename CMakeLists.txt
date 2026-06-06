cmake_minimum_required(VERSION 3.16)

project(LNTHGLfan2025_RoleMods VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Configure Qt6
find_package(Qt6 COMPONENTS Core Gui Widgets Network REQUIRED)

# Automatic compilation helper options
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Output build binary to the /bin folder as required
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin")

# Header & Source lists
set(SOURCES
    main.cpp
    MainWindow.cpp
    ManageModsTab.cpp
    BrowseModsTab.cpp
    ModCard.cpp
    ModManager.cpp
    DllLoader.cpp
    ApiService.cpp
)

set(HEADERS
    MainWindow.h
    ManageModsTab.h
    BrowseModsTab.h
    ModCard.h
    ModManager.h
    DllLoader.h
    ApiService.h
    StyleHelper.h
)

# Resources (for assets if needed, but we will also read logo.png directly from assets/)
set(RESOURCES)

add_executable(LNTHGLfan2025_RoleMods
    ${SOURCES}
    ${HEADERS}
    ${RESOURCES}
)

target_link_libraries(LNTHGLfan2025_RoleMods PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
)
