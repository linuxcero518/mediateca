# Core sources needed by tests (no UI, no Gtk).
set(MEDIATECA_CORE_SOURCES
    "${CMAKE_SOURCE_DIR}/src/util/Format.cpp"
    "${CMAKE_SOURCE_DIR}/src/util/Files.cpp"
    "${CMAKE_SOURCE_DIR}/src/app/Config.cpp"
    "${CMAKE_SOURCE_DIR}/src/model/PriceCalculator.cpp"
    "${CMAKE_SOURCE_DIR}/src/model/CopyQueue.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/Scanner.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/CopyManager.cpp"
)

set(MEDIATECA_TEST_SOURCES
    test_main.cpp
    test_format.cpp
    test_files.cpp
    test_config.cpp
    test_price_calculator.cpp
    test_copy_queue.cpp
    test_scanner.cpp
    test_copy_manager.cpp
)

add_executable(mediateca_tests
    ${MEDIATECA_TEST_SOURCES}
    ${MEDIATECA_CORE_SOURCES}
)

target_include_directories(mediateca_tests PRIVATE
    "${CMAKE_SOURCE_DIR}/include"
    "${CMAKE_SOURCE_DIR}/third_party"
)

# Tests do not link Gtk; only the core dependencies.
if(PkgConfig_FOUND)
    pkg_check_modules(GLIBMM_CORE REQUIRED IMPORTED_TARGET glibmm-2.4)
    target_link_libraries(mediateca_tests PRIVATE PkgConfig::GLIBMM_CORE)
endif()

set_target_properties(mediateca_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
)

# Working directory for temporary test files: build/tests/
target_compile_definitions(mediateca_tests PRIVATE
    MEDIATECA_TEST_TMP_DIR="${CMAKE_CURRENT_BINARY_DIR}"
)
