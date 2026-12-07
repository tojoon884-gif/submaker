cmake_minimum_required(VERSION 3.16)
project(SubMaker VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# The sources contain UTF-8 text (—, …). Without /utf-8, Visual Studio reads them in the
# system code page (CP949 on Korean Windows) and those strings come out garbled.
add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(submaker src/main.cpp src/mainwindow.cpp src/mainwindow.h)
target_link_libraries(submaker PRIVATE Qt6::Widgets)

# App icon (window / taskbar), built into the program
qt_add_resources(submaker "icons" PREFIX "/"
    FILES icons/submaker-16.png icons/submaker-32.png icons/submaker-48.png icons/submaker-64.png
          icons/submaker-128.png icons/submaker-256.png icons/submaker-512.png)

if(WIN32)
    set_target_properties(submaker PROPERTIES WIN32_EXECUTABLE ON)
    target_sources(submaker PRIVATE icons/submaker.rc)   # icon for submaker.exe in Explorer
endif()

# `sudo cmake --install build` adds SubMaker to the Linux menu with its icon
install(TARGETS submaker RUNTIME DESTINATION bin)
if(UNIX AND NOT APPLE)
    install(FILES icons/submaker.desktop DESTINATION share/applications)
    install(FILES icons/submaker.svg DESTINATION share/icons/hicolor/scalable/apps)
    foreach(size 16 32 48 64 128 256 512)
        install(FILES icons/submaker-${size}.png
                DESTINATION share/icons/hicolor/${size}x${size}/apps RENAME submaker.png)
    endforeach()
endif()

# ---------------------------------------------------------------------------
# Debian / Ubuntu / Linux Mint package:
#   cmake -B build-deb -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
#   cmake --build build-deb && cpack --config build-deb/CPackConfig.cmake -B dist
# Result: dist/submaker_<version>_amd64.deb  ->  sudo apt install ./dist/submaker_*.deb
# ---------------------------------------------------------------------------
if(UNIX AND NOT APPLE)
    set(CPACK_GENERATOR "DEB")
    set(CPACK_PACKAGE_NAME "submaker")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_CONTACT "Wonjoon Choi <tojoon884@gmail.com>")
    set(CPACK_PACKAGE_VENDOR "Wonjoon Choi")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Make .srt subtitles from videos with whisper.cpp")
    set(CPACK_PACKAGE_DESCRIPTION
        "SubMaker is a small GUI for whisper.cpp. Pick one or more videos and it writes a .srt\n subtitle file next to each one. whisper.cpp and a model are downloaded separately.")
    set(CPACK_STRIP_FILES TRUE)
    set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
    set(CPACK_DEBIAN_PACKAGE_SECTION "video")
    set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
    set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "https://github.com/tojoon884-gif/submaker")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)   # Qt library dependencies are found automatically
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "ffmpeg")
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)  # submaker_<version>_<arch>.deb
    include(CPack)
endif()
