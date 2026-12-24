cmake_minimum_required(VERSION 3.16)

project(Chatroom LANGUAGES CXX)

# 固定为 C++98 风格，不使用 C++11 及以后的语言特性
set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

find_package(Threads REQUIRED)
find_package(SQLite3 REQUIRED)

if(TARGET SQLite3::SQLite3)
    set(CHATROOM_SQLITE_TARGET SQLite3::SQLite3)
else()
    set(CHATROOM_SQLITE_TARGET SQLite::SQLite3)
endif()

add_subdirectory(common)
add_subdirectory(server)
add_subdirectory(client)
