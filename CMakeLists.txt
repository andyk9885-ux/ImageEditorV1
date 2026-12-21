cmake_minimum_required(VERSION 3.16)
project(ImageEditorV1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_add_executable(ImageEditorV1
    main.cpp
    mainwindow.h
    mainwindow.cpp
    imagetransform.h
    imagetransform.cpp
    imagethreshold.h
    imagethreshold.cpp
)

target_link_libraries(ImageEditorV1 PRIVATE Qt6::Widgets)
set_target_properties(ImageEditorV1 PROPERTIES WIN32_EXECUTABLE ON)
