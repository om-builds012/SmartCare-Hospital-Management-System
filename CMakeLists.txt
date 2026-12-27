cmake_minimum_required(VERSION 3.21)

project(SmartCare
    VERSION 0.1.0
    DESCRIPTION "SmartCare – Integrated Hospital Management System"
    LANGUAGES CXX
)

# C++17 standard (required by project spec)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable Qt's automatic meta-object compiler, resource compiler, and UI compiler
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Export compile_commands.json for VS Code IntelliSense (clangd / cpptools)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Core required Qt 6 modules
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Quick
    QuickControls2
    Network
)

# Optional Qt Quick 3D module (graceful 2D fallback if unavailable)
find_package(Qt6 QUIET COMPONENTS Quick3D)
if(Qt6Quick3D_FOUND)
    message(STATUS "SmartCare: Qt6 Quick3D FOUND — 3D hero welcome scene enabled.")
    set(SMARTCARE_HAS_QUICK3D 1)
else()
    message(STATUS "SmartCare: Qt6 Quick3D NOT found — using polished 2D animated fallback.")
    set(SMARTCARE_HAS_QUICK3D 0)
endif()

# Modern Qt 6 setup helper (available in Qt 6.3+)
if(COMMAND qt_standard_project_setup)
    qt_standard_project_setup()
endif()

# C++ source and header files
set(SMARTCARE_CPP_SOURCES
    main.cpp
    cpp/utils/AppConfig.h
    cpp/utils/AppConfig.cpp
    cpp/api/SupabaseTypes.h
    cpp/api/SupabaseClient.h
    cpp/api/SupabaseClient.cpp
    cpp/services/AuthService.h
    cpp/services/AuthService.cpp
    cpp/services/DashboardService.h
    cpp/services/DashboardService.cpp
    cpp/services/ModuleSpecs.h
    cpp/services/ModuleSpecs.cpp
    cpp/services/ModuleService.h
    cpp/services/ModuleService.cpp
    cpp/services/PatientService.h
    cpp/services/PatientService.cpp
    cpp/services/PatientRecordService.h
    cpp/services/PatientRecordService.cpp
    cpp/managers/AccessControl.h
    cpp/managers/AccessControl.cpp
    cpp/managers/NavigationManager.h
    cpp/managers/NavigationManager.cpp
    cpp/managers/AppController.h
    cpp/managers/AppController.cpp
)

# QML source files
set(SMARTCARE_QML_FILES
    main.qml
    qml/themes/Theme.qml
    qml/layouts/TopNavBar.qml
    qml/components/AppIcon.qml
    qml/components/StatusBadge.qml
    qml/components/StatCard.qml
    qml/components/Hero2DFallback.qml
    qml/pages/LoginPage.qml
    qml/pages/DashboardPage.qml
    qml/pages/PatientsPage.qml
    qml/components/AppButton.qml
    qml/pages/ModulePage.qml
    qml/pages/PatientPanel.qml
    qml/dialogs/ConfirmDialog.qml
)

# Include Hero3DScene.qml only when Qt Quick 3D is installed, so QML compilation
# never fails on systems without the Quick3D module.
if(Qt6Quick3D_FOUND)
    list(APPEND SMARTCARE_QML_FILES qml/components/Hero3DScene.qml)
endif()

# Declare Theme.qml as a QML singleton so every QML file can simply write Theme.primary
set_source_files_properties(qml/themes/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
)

# Main executable
qt_add_executable(SmartCare
    ${SMARTCARE_CPP_SOURCES}
)

# Bundle QML files into the binary as a structured Qt 6 QML module
qt_add_qml_module(SmartCare
    URI SmartCare
    VERSION 1.0
    QML_FILES ${SMARTCARE_QML_FILES}
    RESOURCE_PREFIX /
)

# Pass Quick3D availability macro and include directories
target_include_directories(SmartCare PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/cpp
)

target_compile_definitions(SmartCare PRIVATE
    SMARTCARE_HAS_QUICK3D=${SMARTCARE_HAS_QUICK3D}
    SMARTCARE_VERSION="${PROJECT_VERSION}"
)

# Link Qt 6 libraries
target_link_libraries(SmartCare PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
)

if(Qt6Quick3D_FOUND)
    target_link_libraries(SmartCare PRIVATE Qt6::Quick3D)
endif()

# Windows desktop subsystem (hides extra console window in Release builds)
set_target_properties(SmartCare PROPERTIES
    WIN32_EXECUTABLE $<CONFIG:Release>
    MACOSX_BUNDLE TRUE
    OUTPUT_NAME "SmartCare_Updated"
)

# Copy example config next to executable for easy beginner reference
add_custom_command(TARGET SmartCare POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:SmartCare>/config"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/config/supabase.example.json"
        "$<TARGET_FILE_DIR:SmartCare>/config/supabase.example.json"
    COMMENT "Copying example Supabase configuration alongside SmartCare executable"
)

# Install target
include(GNUInstallDirs)
install(TARGETS SmartCare
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
