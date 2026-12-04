cmake_minimum_required(VERSION 3.16)

project(LegalMateQt VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(LegalMateQt WIN32
    main.cpp
    MainWindow.h
    GraphCanvas.h
    DSAVisualizer.h
)

# Use the exact backend headers from Project1 without duplicating them
target_include_directories(LegalMateQt PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../Project1"
)

target_link_libraries(LegalMateQt PRIVATE Qt6::Widgets)

add_custom_command(TARGET LegalMateQt POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/../Project1/documents.csv"
        "$<TARGET_FILE_DIR:LegalMateQt>/documents.csv"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:LegalMateQt>/assets"
)
