cmake_minimum_required(VERSION 3.10)

project(MercuryCAN)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include("${CMAKE_CURRENT_SOURCE_DIR}/res/cmake/embed_dbc.cmake")

set(DRIVER_SYS "AT90CAN128" CACHE STRING "CAN driver system")
set_property(CACHE DRIVER_SYS PROPERTY STRINGS "AT90CAN128" "Mock" "SocketCAN")

if(DRIVER_SYS STREQUAL "Mock")
    find_package(Threads REQUIRED)

    add_library(
        MercuryCAN
        src/driver/driverInterface.cpp 
        src/driver/mockDriver.cpp
        src/controller/transmitter.cpp 
        src/controller/receiver.cpp
    )

    target_compile_definitions(MercuryCAN PRIVATE __DRIVER_SYS=DRIVER_SYS_MOCK)
    target_link_libraries(MercuryCAN PRIVATE Threads::Threads)
elseif(DRIVER_SYS STREQUAL "AT90CAN128")
    add_library(
        MercuryCAN
        src/driver/driverInterface.cpp
        src/driver/avrDriver.cpp
        src/controller/receiver.cpp
        src/controller/transmitter.cpp 
    )

    file(
        GLOB AVR_LIBSTDCPP_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/lib/avr-libstdcpp/src/*.cc"
    )

    file(
        GLOB AVR_LIBSTDCPP_RUNTIME_SOURCES
         "${CMAKE_CURRENT_SOURCE_DIR}/lib/avr-libstdcpp/runtime/*.cpp"
    )

    target_sources(
        MercuryCAN PRIVATE
        ${AVR_LIBSTDCPP_SOURCES}
        ${AVR_LIBSTDCPP_RUNTIME_SOURCES}
    )

    target_include_directories(
        MercuryCAN PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/lib/avr-libstdcpp/include"
    )
    target_compile_definitions(MercuryCAN PRIVATE __DRIVER_SYS=DRIVER_SYS_AT90CAN128)
elseif(DRIVER_SYS STREQUAL "SocketCAN")
    add_library(
        MercuryCAN
        src/driver/driverInterface.cpp
        src/driver/socketCanDriver.cpp
        src/controller/receiver.cpp
        src/controller/transmitter.cpp
    )
    
    target_compile_definitions(MercuryCAN PRIVATE __DRIVER_SYS=DRIVER_SYS_SOCKETCAN)
    target_link_libraries(MercuryCAN PRIVATE Threads::Threads)
else()
    message(FATAL_ERROR "Unsupported DRIVER_SYS='${DRIVER_SYS}'. Choose AT90CAN128, Mock, or SocketCAN.")
endif()

enable_testing()

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/test)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/example)

target_include_directories(MercuryCAN PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)