add_subdirectory(core)
add_subdirectory(ui)

qt_add_executable(dockyard main.cpp)
set(QML_SOURCES AppButton AppMenuBar AppComboBox AppScrollBar AppSwitch AppToolTip CleanupButton ComposeActions ComposeConfirm ComposeEditor ConfirmDialog ContainerActions CopyButton DetailsPage LineView OutputView SegmentedControl Sparkline StatsCard SettingRow SettingsSection Badge Card EmptyState IconImage PageHeader SearchInput Main Sidebar SidebarItem SettingsPage Toast ContainersPage FilterBar ComposePage ResourcePage DaemonBanner Theme)
set(QML_FILES)
foreach(name IN LISTS QML_SOURCES)
    set(file ${CMAKE_SOURCE_DIR}/qml/${name}.qml)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name}.qml)
    list(APPEND QML_FILES ${file})
endforeach()
set_source_files_properties(${CMAKE_SOURCE_DIR}/qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
set(RESOURCE_FILES ${CMAKE_SOURCE_DIR}/resources/dockyard.svg)
set_source_files_properties(${RESOURCE_FILES} PROPERTIES QT_RESOURCE_ALIAS dockyard.svg)
file(GLOB ICON_FILES ${CMAKE_SOURCE_DIR}/resources/icons/*.svg)
foreach(icon IN LISTS ICON_FILES)
    get_filename_component(icon_name ${icon} NAME)
    set_source_files_properties(${icon} PROPERTIES QT_RESOURCE_ALIAS icons/${icon_name})
endforeach()
qt_add_qml_module(dockyard
    URI Dockyard
    VERSION 1.0
    QML_FILES ${QML_FILES}
    RESOURCES ${RESOURCE_FILES} ${ICON_FILES}
)
qt_add_resources(dockyard release_key PREFIX / BASE ${CMAKE_SOURCE_DIR}/packaging FILES ${CMAKE_SOURCE_DIR}/packaging/release-key.pem)
target_link_libraries(dockyard PRIVATE dockyard_core dockyard_ui Qt6::Widgets Qt6::Quick Qt6::QuickControls2)

include(GNUInstallDirs)
install(TARGETS dockyard RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${CMAKE_SOURCE_DIR}/packaging/dockyard.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES ${CMAKE_SOURCE_DIR}/resources/dockyard.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
