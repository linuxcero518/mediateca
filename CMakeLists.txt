cmake_minimum_required(VERSION 3.16)
project(mediateca VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Generates compile_commands.json for clangd and other language servers.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- Compiler options ---
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# --- Dependencies ---
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-3.0)
    pkg_check_modules(GIOMM REQUIRED IMPORTED_TARGET giomm-2.4)
    pkg_check_modules(GLIBMM REQUIRED IMPORTED_TARGET glibmm-2.4)
    pkg_check_modules(GSTREAMER REQUIRED IMPORTED_TARGET gstreamer-1.0)
endif()

# --- Sources ---
file(GLOB_RECURSE MEDIATECA_LIB_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)
list(FILTER MEDIATECA_LIB_SOURCES EXCLUDE REGEX "/src/main\\.cpp$")

set(MEDIATECA_SOURCES ${MEDIATECA_LIB_SOURCES})

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
    list(APPEND MEDIATECA_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
endif()

# --- Executable ---
if(MEDIATECA_SOURCES)
    add_executable(mediateca ${MEDIATECA_SOURCES})

    target_include_directories(mediateca PRIVATE
        include
        third_party
    )

    target_link_libraries(mediateca PRIVATE
        PkgConfig::GTKMM
        PkgConfig::GIOMM
        PkgConfig::GLIBMM
        PkgConfig::GSTREAMER
    )

    if(WIN32)
        target_link_libraries(mediateca PRIVATE winmm)
    endif()

    # --- Translations ---
    find_package(Gettext QUIET)
    if(GETTEXT_FOUND)
        file(GLOB PO_FILES "${CMAKE_CURRENT_SOURCE_DIR}/po/*.po")
        foreach(PO ${PO_FILES})
            get_filename_component(LANG ${PO} NAME_WE)
            set(MO_DIR "${CMAKE_CURRENT_BINARY_DIR}/locale/${LANG}/LC_MESSAGES")
            set(MO_FILE "${MO_DIR}/mediateca.mo")
            add_custom_command(
                OUTPUT ${MO_FILE}
                COMMAND ${CMAKE_COMMAND} -E make_directory ${MO_DIR}
                COMMAND msgfmt -o ${MO_FILE} ${PO}
                DEPENDS ${PO}
                COMMENT "Compiling translation ${LANG}"
            )
            list(APPEND MO_FILES ${MO_FILE})
        endforeach()
        add_custom_target(mediateca_translations ALL DEPENDS ${MO_FILES})
        add_dependencies(mediateca mediateca_translations)
    endif()

    # --- Installation ---
    include(GNUInstallDirs)
    install(TARGETS mediateca RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

    if(GETTEXT_FOUND)
        install(DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/locale/"
                DESTINATION ${CMAKE_INSTALL_DATADIR}/locale)
    endif()

    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/mediateca.desktop"
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/logo.png"
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps
            RENAME mediateca.png)
endif()

# --- Tests ---
option(MEDIATECA_BUILD_TESTS "Build unit tests" OFF)
if(MEDIATECA_BUILD_TESTS)
    add_subdirectory(tests)
endif()
