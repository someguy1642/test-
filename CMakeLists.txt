cmake_minimum_required(VERSION 3.20)
project(BlueRayCopier VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Link OpenSSL statically in macOS bundles so users do not need a separate
# OpenSSL installation. The Qt frameworks are bundled by macdeployqt.
if(APPLE)
    set(OPENSSL_USE_STATIC_LIBS TRUE)
endif()
find_package(OpenSSL 3.0 REQUIRED COMPONENTS Crypto)

add_library(bdc_core
    src/copier.cpp
    src/drive_enumerator.cpp
)
target_include_directories(bdc_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(bdc_core PUBLIC OpenSSL::Crypto)
target_compile_definitions(bdc_core PRIVATE BDC_VERSION="${PROJECT_VERSION}")

if(WIN32)
    target_link_libraries(bdc_core PRIVATE Shlwapi)
endif()

add_executable(blue-ray-copier src/main.cpp)
target_link_libraries(blue-ray-copier PRIVATE bdc_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(bdc_tests tests/core_tests.cpp)
    target_link_libraries(bdc_tests PRIVATE bdc_core)
    add_test(NAME bdc_core_tests COMMAND bdc_tests)
endif()

if(MSVC)
    target_compile_options(bdc_core PRIVATE /W4 /permissive-)
    target_compile_options(blue-ray-copier PRIVATE /W4 /permissive-)
else()
    target_compile_options(bdc_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    target_compile_options(blue-ray-copier PRIVATE -Wall -Wextra -Wpedantic)
endif()

# The GUI is optional so the portable core remains buildable on headless systems.
find_package(Qt6 6.2 COMPONENTS Widgets Concurrent QUIET)
if(Qt6_FOUND)
    if(APPLE)
        add_executable(blue-ray-copier-gui MACOSX_BUNDLE src/gui_main.cpp)
        set_target_properties(blue-ray-copier-gui PROPERTIES
            OUTPUT_NAME "BlueRayCopier"
            MACOSX_BUNDLE_GUI_IDENTIFIER "org.blueraycopier.app"
            MACOSX_BUNDLE_BUNDLE_NAME "BlueRayCopier"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
            MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/Info.plist.in"
        )
    else()
        add_executable(blue-ray-copier-gui src/gui_main.cpp)
    endif()
    target_link_libraries(blue-ray-copier-gui PRIVATE bdc_core Qt6::Widgets Qt6::Concurrent)
    if(APPLE)
        qt_finalize_executable(blue-ray-copier-gui)
    endif()
    if(MSVC)
        target_compile_options(blue-ray-copier-gui PRIVATE /W4 /permissive-)
    else()
        target_compile_options(blue-ray-copier-gui PRIVATE -Wall -Wextra -Wpedantic)
    endif()
else()
    message(STATUS "Qt 6 Widgets not found: GUI target disabled; CLI/core remain available")
endif()
