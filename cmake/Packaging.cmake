# Builds the .deb, .rpm and .tar.gz with cpack, named the way the updater looks for them.
set(CPACK_PACKAGE_NAME dockyard)
set(CPACK_PACKAGE_VENDOR "Lusan Sapkota")
set(CPACK_PACKAGE_CONTACT "Lusan Sapkota")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Manage all your Docker containers and compose projects in one window")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/Lusan-sapkota/dockyard")
set(CPACK_RESOURCE_FILE_LICENSE ${CMAKE_SOURCE_DIR}/LICENSE)
set(CPACK_PACKAGE_FILE_NAME dockyard-${PROJECT_VERSION}-linux-x86_64)
set(CPACK_STRIP_FILES ON)

set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_SECTION utils)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-templates, qml6-module-qtquick-window, qml6-module-qtquick-dialogs, qml6-module-qt-labs-platform, qml6-module-qtqml-workerscript, qml6-module-qtqml-models, qt6-svg-plugins")
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "docker.io | docker-ce, pkexec | policykit-1")

set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
set(CPACK_RPM_PACKAGE_LICENSE GPL-3.0-only)
set(CPACK_RPM_PACKAGE_REQUIRES "qt6-qtdeclarative, qt6-qtsvg")
set(CPACK_RPM_PACKAGE_AUTOREQ ON)

include(CPack)
