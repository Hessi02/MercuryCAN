cmake_minimum_required(VERSION 3.20)

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(CMAKE_C_STANDARD 23)
set(CMAKE_CXX_STANDARD 23)

set(CMAKE_C_COMPILER x86_64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER x86_64-linux-gnu-g++)

project(SocketCAN_example LANGUAGES CXX)

include(FetchContent)

set(BUILD_MERCURYCAN_DRIVER SocketCAN)
set(MERCURYCAN_SOCKETCAN_INTERFACE vcan0)

FetchContent_Declare(
    MercuryCAN
    GIT_REPOSITORY https://github.com/Hessi02/MercuryCAN.git
    GIT_TAG main 
)

FetchContent_MakeAvailable(MercuryCAN)

add_executable(
    SocketCAN_example
    main.cpp
)

target_link_libraries(
    SocketCAN_example PRIVATE
    MercuryCAN::MercuryCAN
)
