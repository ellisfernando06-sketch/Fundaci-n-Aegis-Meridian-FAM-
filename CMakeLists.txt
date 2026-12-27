# Fundación Aegis-Meridian Bot
# Proyecto 100% C++ (C++20) - Sin Java ni JavaScript
# Librería: D++ (DPP) + SQLite3

cmake_minimum_required(VERSION 3.16)
project(AegisMeridianBotCpp VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(dpp CONFIG REQUIRED)
find_package(SQLite3 REQUIRED)

include_directories(src)

file(GLOB_RECURSE SOURCES "src/*.cpp" "src/*.hpp")

add_executable(aegis_bot ${SOURCES})

target_link_libraries(aegis_bot 
    PRIVATE 
    dpp::dpp 
    SQLite::SQLite3
)

configure_file(.env.example .env.example COPYONLY)
