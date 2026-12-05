add_subdirectory(core)

qt_add_executable(dockyard main.cpp)
set(QML_SOURCES Main Sidebar SidebarItem PagePlaceholder Theme)
set(QML_FILES)
foreach(name IN LISTS QML_SOURCES)
    set(file ${CMAKE_SOURCE_DIR}/qml/${name}.qml)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name}.qml)
    list(APPEND QML_FILES ${file})
endforeach()
set_source_files_properties(${CMAKE_SOURCE_DIR}/qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
set_source_files_properties(${CMAKE_SOURCE_DIR}/resources/dockyard.svg PROPERTIES QT_RESOURCE_ALIAS dockyard.svg)
qt_add_qml_module(dockyard
    URI Dockyard
    VERSION 1.0
    QML_FILES ${QML_FILES}
    RESOURCES ${CMAKE_SOURCE_DIR}/resources/dockyard.svg
)
target_link_libraries(dockyard PRIVATE dockyard_core Qt6::Widgets Qt6::Quick Qt6::QuickControls2)
