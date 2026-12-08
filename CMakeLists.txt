cmake_minimum_required(VERSION 3.16)
project(fcitx5-vnwin VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_FCITX5_ADDON "Build the Fcitx5 addon shared library" ON)
option(BUILD_TESTS "Build unit tests" ON)

add_library(vn_engine STATIC src/vn_engine.cpp)
target_include_directories(vn_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
set_target_properties(vn_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(BUILD_TESTS)
    enable_testing()
    add_executable(test_vn_engine tests/test_vn_engine.cpp)
    target_link_libraries(test_vn_engine PRIVATE vn_engine)
    add_test(NAME test_vn_engine COMMAND test_vn_engine)

    add_executable(test_vn_syllables_exhaustive tests/test_vn_syllables_exhaustive.cpp)
    target_link_libraries(test_vn_syllables_exhaustive PRIVATE vn_engine)
    add_test(NAME test_vn_syllables_exhaustive COMMAND test_vn_syllables_exhaustive)
endif()

if(BUILD_FCITX5_ADDON)
    find_package(Fcitx5Core 5.0 REQUIRED)
    include(FeatureSummary)

    add_library(vnwin MODULE src/vnwin.cpp)
    target_link_libraries(vnwin PRIVATE vn_engine Fcitx5::Core)
    set_target_properties(vnwin PROPERTIES PREFIX "lib")

    install(TARGETS vnwin DESTINATION "${FCITX_INSTALL_ADDONDIR}")

    configure_file(data/vnwin-addon.conf.in.in "${CMAKE_CURRENT_BINARY_DIR}/vnwin.conf" @ONLY)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/vnwin.conf"
            DESTINATION "${FCITX_INSTALL_PKGDATADIR}/addon")

    configure_file(data/vnwin.conf.in "${CMAKE_CURRENT_BINARY_DIR}/vnwin-im.conf" COPYONLY)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/vnwin-im.conf"
            RENAME "vnwin.conf"
            DESTINATION "${FCITX_INSTALL_PKGDATADIR}/inputmethod")
endif()
