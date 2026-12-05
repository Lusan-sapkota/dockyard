# Reads the version from the newest v* git tag, so the app, the packages and the release always agree.
set(DOCKYARD_FALLBACK_VERSION 0.1.0)
find_package(Git QUIET)
if(GIT_FOUND AND NOT DEFINED DOCKYARD_VERSION)
    execute_process(COMMAND ${GIT_EXECUTABLE} describe --tags --match "v[0-9]*" --dirty
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} OUTPUT_VARIABLE describe
        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET RESULT_VARIABLE failed)
    if(NOT failed)
        string(REGEX REPLACE "^v" "" DOCKYARD_VERSION "${describe}")
    endif()
endif()
# Source tarballs have no git history, so the release job writes the version into a VERSION file.
if(NOT DEFINED DOCKYARD_VERSION AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/VERSION)
    file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/VERSION DOCKYARD_VERSION LIMIT_COUNT 1)
endif()
if(NOT DEFINED DOCKYARD_VERSION)
    set(DOCKYARD_VERSION ${DOCKYARD_FALLBACK_VERSION})
endif()
string(REGEX MATCH "^[0-9]+\\.[0-9]+\\.[0-9]+" DOCKYARD_RELEASE_VERSION "${DOCKYARD_VERSION}")
# Reconfigures when a commit or tag moves HEAD, so the version is never stale.
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/.git)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/.git/logs/HEAD ${CMAKE_CURRENT_SOURCE_DIR}/.git/refs/tags)
endif()
