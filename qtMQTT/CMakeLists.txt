cmake_minimum_required(VERSION 3.19)
project(qtMQTT LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Charts)

qt_standard_project_setup()

qt_add_executable(qtMQTT
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    mqttclient.cpp
    mqttclient.h
)

set(PAHO_ROOT "C:/libs/paho")

target_include_directories(qtMQTT
    PRIVATE
    "${PAHO_ROOT}/include"
)

target_link_libraries(qtMQTT
    PRIVATE
    Qt::Core
    Qt::Widgets
    Qt::Charts
    "${PAHO_ROOT}/lib/libpaho-mqttpp3-static.a"
    "${PAHO_ROOT}/lib/libpaho-mqtt3a.dll.a"
    "${PAHO_ROOT}/lib/libpaho-mqtt3c.dll.a"
)

add_custom_command(TARGET qtMQTT POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${PAHO_ROOT}/bin/libpaho-mqtt3a.dll"
        "${PAHO_ROOT}/bin/libpaho-mqtt3c.dll"
        $<TARGET_FILE_DIR:qtMQTT>
)

install(TARGETS qtMQTT
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET qtMQTT
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})