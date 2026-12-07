cmake_minimum_required(VERSION 3.16)
project(SubMaker VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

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
