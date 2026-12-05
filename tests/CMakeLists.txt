qt_add_executable(test_appinfo test_appinfo.cpp)
target_link_libraries(test_appinfo PRIVATE dockyard_core Qt6::Test)
add_test(NAME appinfo COMMAND test_appinfo)
