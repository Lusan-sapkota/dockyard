add_subdirectory(core)

qt_add_executable(dockyard main.cpp)
set_source_files_properties(../qml/Main.qml PROPERTIES QT_RESOURCE_ALIAS Main.qml)
set_source_files_properties(../resources/dockyard.svg PROPERTIES QT_RESOURCE_ALIAS dockyard.svg)
qt_add_qml_module(dockyard
    URI Dockyard
    VERSION 1.0
    QML_FILES ../qml/Main.qml
    RESOURCES ../resources/dockyard.svg
)
target_link_libraries(dockyard PRIVATE dockyard_core Qt6::Widgets Qt6::Quick Qt6::QuickControls2)
