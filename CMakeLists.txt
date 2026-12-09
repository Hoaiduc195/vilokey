cmake_minimum_required(VERSION 3.16)
project(fcitx5-vilokey VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_FCITX5_ADDON "Build the Fcitx5 addon shared library" ON)
option(BUILD_TESTS "Build unit tests" ON)

include(GNUInstallDirs)

set(VILOKEY_ADDON_WARNINGS
    -Wall -Wextra -Wpedantic -Wshadow -Woverloaded-virtual -Wformat=2)
set(VILOKEY_STRICT_WARNINGS
    ${VILOKEY_ADDON_WARNINGS} -Wconversion -Wsign-conversion -Wcast-qual -Wold-style-cast)

add_library(vn_engine STATIC src/vn_engine.cpp)
target_include_directories(vn_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
set_target_properties(vn_engine PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON)
target_compile_options(vn_engine PRIVATE ${VILOKEY_STRICT_WARNINGS})

add_executable(vilokey-sim src/vilokey_sim.cpp)
target_link_libraries(vilokey-sim PRIVATE vn_engine)
target_compile_options(vilokey-sim PRIVATE ${VILOKEY_STRICT_WARNINGS})
install(TARGETS vilokey-sim DESTINATION "${CMAKE_INSTALL_BINDIR}")

if(BUILD_TESTS)
    enable_testing()
    add_executable(test_vn_engine tests/test_vn_engine.cpp)
    target_link_libraries(test_vn_engine PRIVATE vn_engine)
    target_compile_options(test_vn_engine PRIVATE ${VILOKEY_STRICT_WARNINGS})
    add_test(NAME test_vn_engine COMMAND test_vn_engine)

    add_executable(test_vn_syllables_exhaustive tests/test_vn_syllables_exhaustive.cpp)
    target_link_libraries(test_vn_syllables_exhaustive PRIVATE vn_engine)
    target_compile_options(test_vn_syllables_exhaustive PRIVATE ${VILOKEY_STRICT_WARNINGS})
    add_test(NAME test_vn_syllables_exhaustive COMMAND test_vn_syllables_exhaustive)

    add_executable(test_rounds_audit tests/test_rounds_audit.cpp)
    target_link_libraries(test_rounds_audit PRIVATE vn_engine)
    target_compile_options(test_rounds_audit PRIVATE ${VILOKEY_STRICT_WARNINGS})
    add_test(NAME test_rounds_audit COMMAND test_rounds_audit)

    add_executable(test_invariants tests/test_invariants.cpp)
    target_link_libraries(test_invariants PRIVATE vn_engine)
    target_compile_options(test_invariants PRIVATE ${VILOKEY_STRICT_WARNINGS})
    add_test(NAME test_invariants COMMAND test_invariants)

    add_executable(test_bilingual_corpus tests/test_bilingual_corpus.cpp)
    target_link_libraries(test_bilingual_corpus PRIVATE vn_engine)
    target_compile_options(test_bilingual_corpus PRIVATE ${VILOKEY_STRICT_WARNINGS})
    add_test(NAME test_bilingual_corpus COMMAND test_bilingual_corpus)

    add_executable(test_benchmark tests/test_benchmark.cpp)
    target_link_libraries(test_benchmark PRIVATE vn_engine)
    target_compile_options(test_benchmark PRIVATE ${VILOKEY_STRICT_WARNINGS})
    add_test(NAME test_benchmark COMMAND test_benchmark)

    find_package(Threads REQUIRED)
    add_executable(test_thread_safety tests/test_thread_safety.cpp)
    target_link_libraries(test_thread_safety PRIVATE vn_engine Threads::Threads)
    target_compile_options(test_thread_safety PRIVATE ${VILOKEY_STRICT_WARNINGS})
    add_test(NAME test_thread_safety COMMAND test_thread_safety)

    add_test(NAME test_cli_tools
             COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cli_tools.sh"
                     "$<TARGET_FILE:vilokey-sim>"
                     "${CMAKE_CURRENT_BINARY_DIR}/cli_test_sandbox")
endif()

if(BUILD_FCITX5_ADDON)
    find_package(Fcitx5Core 5.0 REQUIRED)
    include(FeatureSummary)

    add_library(vilokey MODULE src/vilokey.cpp)
    target_link_libraries(vilokey PRIVATE vn_engine Fcitx5::Core)
    set_target_properties(vilokey PROPERTIES
        PREFIX "lib"
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON)
    target_compile_options(vilokey PRIVATE ${VILOKEY_ADDON_WARNINGS})

    if(BUILD_TESTS)
        add_executable(test_fcitx5_integration tests/test_fcitx5_integration.cpp src/vilokey.cpp)
        target_link_libraries(test_fcitx5_integration PRIVATE vn_engine Fcitx5::Core)
        target_compile_options(test_fcitx5_integration PRIVATE ${VILOKEY_ADDON_WARNINGS})
        add_test(NAME test_fcitx5_integration COMMAND test_fcitx5_integration)
    endif()

    install(TARGETS vilokey DESTINATION "${FCITX_INSTALL_ADDONDIR}")

    configure_file(data/vilokey-addon.conf.in.in "${CMAKE_CURRENT_BINARY_DIR}/vilokey.conf" @ONLY)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/vilokey.conf"
            DESTINATION "${FCITX_INSTALL_PKGDATADIR}/addon")

    configure_file(data/vilokey.conf.in "${CMAKE_CURRENT_BINARY_DIR}/vilokey-im.conf" COPYONLY)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/vilokey-im.conf"
            RENAME "vilokey.conf"
            DESTINATION "${FCITX_INSTALL_PKGDATADIR}/inputmethod")

    install(FILES data/fcitx-vilokey.svg
            DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps")
    install(FILES data/fcitx-vilokey.svg
            RENAME "org.fcitx.Fcitx5.fcitx-vilokey.svg"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps")
    install(FILES data/fcitx-vilokey-en.svg
            DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps")
    install(FILES data/fcitx-vilokey-en.svg
            RENAME "org.fcitx.Fcitx5.fcitx-vilokey-en.svg"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps")

    install(PROGRAMS scripts/vilokey-ctl.sh
            RENAME "vilokey-ctl"
            DESTINATION "${CMAKE_INSTALL_BINDIR}")
    install(PROGRAMS scripts/vilokey-doctor.sh
            RENAME "vilokey-doctor"
            DESTINATION "${CMAKE_INSTALL_BINDIR}")

    install(FILES
            data/waybar-vilokey.jsonc
            data/waybar-vilokey.css
            data/vilokey-macros.sample.txt
            DESTINATION "${CMAKE_INSTALL_DOCDIR}")
endif()
