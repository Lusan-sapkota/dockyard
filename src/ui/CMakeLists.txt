add_library(dockyard_ui STATIC appsettings.cpp cleaner.cpp composemodel.cpp containermodel.cpp filtermodel.cpp iconprovider.cpp inspector.cpp linemodel.cpp liveupdates.cpp logfeed.cpp notifier.cpp statsfeed.cpp trayicon.cpp resourcemodel.cpp updater.cpp)
target_include_directories(dockyard_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(dockyard_ui PUBLIC dockyard_core Qt6::Core Qt6::Gui Qt6::Quick Qt6::Svg Qt6::Concurrent Qt6::Widgets)
