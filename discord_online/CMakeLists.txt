cmake_minimum_required(VERSION 3.16)
project(discord_online LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Svg)

add_executable(discord_online
    main.cpp
)

target_link_libraries(discord_online PRIVATE
    Qt6::Widgets
    Qt6::Svg
)

add_custom_command(TARGET discord_online POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/discord_logo.svg
        $<TARGET_FILE_DIR:discord_online>/discord_logo.svg
)
