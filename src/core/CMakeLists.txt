add_library(dockyard_core STATIC appinfo.cpp composefile.cpp composeproject.cpp composerunner.cpp container.cpp daemoncontrol.cpp details.cpp dockercontext.cpp dockerclient.cpp eventstream.cpp httpresponse.cpp httpstream.cpp logdemuxer.cpp projectregistry.cpp prune.cpp release.cpp resource.cpp stats.cpp terminal.cpp)
target_include_directories(dockyard_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(dockyard_core PRIVATE DOCKYARD_VERSION="${DOCKYARD_VERSION}")
target_link_libraries(dockyard_core PUBLIC Qt6::Core Qt6::Network PRIVATE OpenSSL::Crypto)
