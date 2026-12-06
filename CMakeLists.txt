cmake_minimum_required(VERSION 3.20)

project(MercuryCAN VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(BUILD_MERCURYCAN_TESTS "Build MercuryCAN tests" ON)
option(BUILD_MERCURYCAN_EXAMPLES "Build MercuryCAN examples" ON)

find_package(Threads REQUIRED)

add_library(
    MercuryCAN
    src/driver/driverInterface.cpp 
    src/driver/avrDriver.cpp
    src/driver/mockDriver.cpp
    src/controller/transmitter.cpp 
    src/controller/receiver.cpp
)

if (CMAKE_SYSTEM_PROCESSOR STREQUAL "avr")
    message("[${CMAKE_SYSTEM_PROCESSOR}] Including avr-libstcpp to enable STL support." )

    target_sources(
        MercuryCAN PRIVATE
        ${AVR_LIBSTDCPP_SOURCES}
        ${AVR_LIBSTDCPP_RUNTIME_SOURCES}
    )

    target_include_directories(
        MercuryCAN PUBLIC
        "$<BUILD_INTERFACE:${AVR_LIBSTDCPP_INCLUDE_DIR}>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    )
    
    target_compile_definitions(
        MercuryCAN PRIVATE 
        CMAKE_DRIVER_NAME=MercuryCAN::Driver::AvrDriver
    )
elseif()
    message("[${CMAKE_SYSTEM_PROCESSOR}] Linking Threads::Threads to target build." )
    
    target_compile_definitions(
        MercuryCAN PRIVATE 
        CMAKE_DRIVER_NAME=MercuryCAN::Driver::MockDriver
    )

    target_link_libraries(
        MercuryCAN PUBLIC 
        Threads::Threads
    )
endif()

target_include_directories(
    MercuryCAN PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)

if(BUILD_MERCURYCAN_TESTS)
    include(CTest)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/test)
endif()

if(BUILD_MERCURYCAN_EXAMPLES)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/example)
endif()
