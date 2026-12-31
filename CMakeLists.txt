cmake_minimum_required(VERSION 3.16)
project(timediff VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(timediff
    src/timediff.cpp
)

# Used when building the library as shared (Debian packaging does this).
set_target_properties(timediff PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
)

target_include_directories(timediff
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

add_executable(timediff-cli
    cli/main.cpp
)

target_link_libraries(timediff-cli
    timediff
)

target_compile_definitions(timediff-cli PRIVATE
    TIMEDIFF_VERSION="${PROJECT_VERSION}"
)

# ---------- install library ----------
install(TARGETS timediff
        EXPORT timediffTargets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

# ---------- install cli ----------
install(TARGETS timediff-cli
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# ---------- install headers ----------
install(DIRECTORY include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# ---------- export targets ----------
install(EXPORT timediffTargets
        NAMESPACE timediff::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/timediff
)

# ---------- config file ----------
configure_package_config_file(
    cmake/timediffConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/timediffConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/timediff
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/timediffConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/timediffConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/timediffConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/timediff
)
