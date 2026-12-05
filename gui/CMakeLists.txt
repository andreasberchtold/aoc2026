# --- Find Qt -----------------------------------------------------------------
# Tries the normal search first (CMAKE_PREFIX_PATH / Qt6_DIR). If that fails on
# Windows, it looks for the newest Qt in the default installer location
# C:/Qt/<version>/msvc20xx_64, so usually no configuration is needed.
find_package(Qt6 6.5 QUIET COMPONENTS Widgets Concurrent)

if(NOT Qt6_FOUND AND MSVC)
    file(GLOB _aoc_qt_candidates LIST_DIRECTORIES true "C:/Qt/6.*/msvc*_64")
    if(_aoc_qt_candidates)
        list(SORT _aoc_qt_candidates COMPARE NATURAL ORDER DESCENDING)
        list(GET _aoc_qt_candidates 0 _aoc_qt_root)
        message(STATUS "Trying Qt from ${_aoc_qt_root}")
        list(APPEND CMAKE_PREFIX_PATH "${_aoc_qt_root}")
        find_package(Qt6 6.5 QUIET COMPONENTS Widgets Concurrent)
    endif()
endif()

if(NOT Qt6_FOUND)
    message(WARNING
        "Qt 6.5+ not found - the GUI (aoc_gui) is skipped, the CLI still builds.\n"
        "Install Qt (MSVC 2022 64-bit) or set CMAKE_PREFIX_PATH to e.g. C:/Qt/6.8.3/msvc2022_64.")
    return()
endif()

message(STATUS "Building GUI with Qt ${Qt6_VERSION}")

# Enables AUTOMOC (Qt's code generator for Q_OBJECT classes) and friends.
qt_standard_project_setup()

# --- The GUI executable ------------------------------------------------------
# WIN32 = Windows GUI application (no console window).
qt_add_executable(aoc_gui WIN32
    main.cpp
    main_window.hpp
    main_window.cpp
)

target_link_libraries(aoc_gui PRIVATE
    aoc_days
    aoc_core
    Qt6::Widgets
    Qt6::Concurrent
)

aoc_set_warnings(aoc_gui)

# --- Make the .exe runnable from VS Code -------------------------------------
# Copies the needed Qt DLLs next to aoc_gui.exe after every build.
if(WIN32)
    get_filename_component(_aoc_qt_prefix "${Qt6_DIR}/../../.." ABSOLUTE)
    find_program(AOC_WINDEPLOYQT windeployqt
        HINTS "${_aoc_qt_prefix}/bin" "${QT6_INSTALL_PREFIX}/bin")
    if(AOC_WINDEPLOYQT)
        add_custom_command(TARGET aoc_gui POST_BUILD
            COMMAND "${AOC_WINDEPLOYQT}" --no-translations --no-compiler-runtime
                    "$<TARGET_FILE:aoc_gui>"
            COMMENT "Deploying Qt DLLs next to aoc_gui.exe"
            VERBATIM)
    else()
        message(WARNING "windeployqt not found - add the Qt bin folder to PATH to run aoc_gui.")
    endif()
endif()
