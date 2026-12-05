qt_add_executable(test_appinfo test_appinfo.cpp)
target_link_libraries(test_appinfo PRIVATE dockyard_core Qt6::Test)
add_test(NAME appinfo COMMAND test_appinfo)

qt_add_executable(test_docker test_docker.cpp)
target_link_libraries(test_docker PRIVATE dockyard_core dockyard_ui Qt6::Gui Qt6::Test)
add_test(NAME docker COMMAND test_docker)
