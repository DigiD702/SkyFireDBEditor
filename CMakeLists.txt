#
# SkyFireDBEditor - Standalone database editor for Project SkyFire
# Inspired by Keira3 (AzerothCore). Optional contrib tool; not part of the core build.
#

cmake_minimum_required(VERSION 3.27.7)
project(SkyFireDBEditor VERSION 0.2.5 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

option(SKYFIRE_DB_EDITOR_BUILD_TESTS "Build SkyFireDBEditor unit tests" OFF)
option(SKYFIRE_DB_EDITOR_BUNDLE_SPELL_CSV "Copy Spell.csv next to the built executable" ON)

set(SKYFIRE_DB_EDITOR_SPELL_CSV
    "${CMAKE_CURRENT_SOURCE_DIR}/dbc_export/Spell.csv"
    CACHE FILEPATH "Path to exported Spell.csv used for spell name previews")

# Bundled FindMySQL.cmake (vendored from Project SkyFire).
list(PREPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if(NOT DEFINED MYSQL_ROOT AND EXISTS "C:/tools/mysql/current")
    set(MYSQL_ROOT "C:/tools/mysql/current" CACHE PATH "MySQL client root directory")
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
find_package(MySQL REQUIRED MODULE)

set(SKYFIRE_DB_EDITOR_SOURCES
    src/main.cpp
    src/core/ApplicationSettings.cpp
    src/core/DatabaseConnection.cpp
    src/core/DatabaseRow.cpp
    src/core/DatabaseRowUtils.cpp
    src/core/UnusedGuidFinder.cpp
    src/core/SqlQueryBuilder.cpp
    src/core/TableMetadata.cpp
    src/core/WikiFieldHints.cpp
    src/core/FieldTooltip.cpp
    src/core/StaticFieldOptions.cpp
    src/core/EntitySearchQueries.cpp
    src/core/EntityNameResolver.cpp
    src/core/DbcCsvResolver.cpp
    src/core/EditorCrossReferences.cpp
    src/core/FlagDefinitions.cpp
    src/core/SmartAiOptions.cpp
    src/core/SmartAiDescriptions.cpp
    src/core/SmartScriptComment.cpp
    src/ui/FlagSelectorDialog.cpp
    src/ui/FlagValueEditor.cpp
    src/ui/EntitySearchDialog.cpp
    src/ui/SidebarTreeWidget.cpp
    src/ui/SidebarConnectionPanel.cpp
    src/ui/SmartScriptsEditorWidget.cpp
    src/ui/ConnectionDialog.cpp
    src/ui/MainWindow.cpp
    src/ui/SqlOutputWidget.cpp
    src/ui/DashboardPage.cpp
    src/ui/UnusedGuidSearchPage.cpp
    src/ui/editors/EditorPage.cpp
    src/ui/editors/SingleRowEditorPage.cpp
    src/ui/editors/CreatureEditorPage.cpp
    src/ui/editors/CreatureLinkedEditorPage.cpp
    src/ui/editors/LootTemplateEditorPage.cpp
    src/ui/editors/TableRowsEditorPage.cpp
    src/ui/editors/ItemEditorPage.cpp
    src/ui/editors/GameObjectEditorPage.cpp
    src/ui/editors/GameObjectLinkedEditorPage.cpp
    src/ui/editors/QuestEditorPage.cpp
    src/ui/editors/QuestLinkedEditorPage.cpp
    src/ui/editors/ConfiguredSingleRowEditorPage.cpp
    src/ui/editors/SpellDbcEditorPage.cpp
    src/ui/editors/SmartScriptsEditorPage.cpp
    src/ui/editors/SqlEditorPage.cpp
    src/resources/resources.qrc
)

add_executable(SkyFireDBEditor ${SKYFIRE_DB_EDITOR_SOURCES})

if(WIN32)
    set(APP_ICON_ICO "${CMAKE_CURRENT_SOURCE_DIR}/src/resources/app_icon.ico")
    add_custom_command(
        OUTPUT "${APP_ICON_ICO}"
        COMMAND powershell -ExecutionPolicy Bypass -File
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/generate_app_icon.ps1"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/resources/app_icon.png"
        COMMENT "Regenerate Windows ICO from app_icon.png"
    )
    add_custom_target(generate_app_icon DEPENDS "${APP_ICON_ICO}")
    add_dependencies(SkyFireDBEditor generate_app_icon)

    target_sources(SkyFireDBEditor PRIVATE src/resources/app_icon.rc)
endif()

target_include_directories(SkyFireDBEditor PRIVATE
    src
    ${MYSQL_INCLUDE_DIR}
)

target_link_libraries(SkyFireDBEditor PRIVATE
    Qt6::Core
    Qt6::Widgets
    ${MYSQL_LIBRARY}
)

if(WIN32 AND MYSQL_DLL)
    add_custom_command(TARGET SkyFireDBEditor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${MYSQL_DLL}"
            "$<TARGET_FILE_DIR:SkyFireDBEditor>"
        COMMENT "Copy libmysql.dll next to SkyFireDBEditor"
    )

    # MySQL 9+ moved mysql_native_password out of libmysql into a loadable plugin.
    get_filename_component(MYSQL_DLL_DIR "${MYSQL_DLL}" DIRECTORY)
    set(MYSQL_NATIVE_PASSWORD_PLUGIN "${MYSQL_DLL_DIR}/plugin/mysql_native_password.dll")
    if(EXISTS "${MYSQL_NATIVE_PASSWORD_PLUGIN}")
        add_custom_command(TARGET SkyFireDBEditor POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:SkyFireDBEditor>/plugin"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${MYSQL_NATIVE_PASSWORD_PLUGIN}"
                "$<TARGET_FILE_DIR:SkyFireDBEditor>/plugin"
            COMMENT "Copy mysql_native_password.dll client plugin next to SkyFireDBEditor"
        )
    endif()
endif()

if(SKYFIRE_DB_EDITOR_BUNDLE_SPELL_CSV)
    if(EXISTS "${SKYFIRE_DB_EDITOR_SPELL_CSV}")
        message(STATUS "SkyFireDBEditor: bundling Spell.csv from ${SKYFIRE_DB_EDITOR_SPELL_CSV}")
        add_custom_command(TARGET SkyFireDBEditor POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:SkyFireDBEditor>/dbc_export"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${SKYFIRE_DB_EDITOR_SPELL_CSV}"
                "$<TARGET_FILE_DIR:SkyFireDBEditor>/dbc_export/Spell.csv"
            COMMENT "Copy Spell.csv into the output directory for spell name previews"
        )
    else()
        message(WARNING "SkyFireDBEditor: Spell.csv not found at ${SKYFIRE_DB_EDITOR_SPELL_CSV}. Spell previews will show Spell #ID until you export Spell.csv or set SKYFIRE_DB_EDITOR_SPELL_CSV.")
    endif()
endif()

if(WIN32)
    get_target_property(_qt_qmake Qt6::qmake IMPORTED_LOCATION)
    if(_qt_qmake)
        get_filename_component(_qt_bin_dir "${_qt_qmake}" DIRECTORY)
        find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${_qt_bin_dir}")
        if(WINDEPLOYQT_EXECUTABLE)
            add_custom_command(TARGET SkyFireDBEditor POST_BUILD
                COMMAND "${WINDEPLOYQT_EXECUTABLE}" "$<TARGET_FILE:SkyFireDBEditor>"
                COMMENT "Deploy Qt runtime dependencies with windeployqt"
            )
        endif()
    endif()

    set_target_properties(SkyFireDBEditor PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

install(TARGETS SkyFireDBEditor RUNTIME DESTINATION bin)

if(SKYFIRE_DB_EDITOR_BUNDLE_SPELL_CSV AND EXISTS "${SKYFIRE_DB_EDITOR_SPELL_CSV}")
    install(FILES "${SKYFIRE_DB_EDITOR_SPELL_CSV}" DESTINATION bin/dbc_export)
endif()
