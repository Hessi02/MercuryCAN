cmake_minimum_required(VERSION 3.20)

project(MercuryCAN VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(MERCURYCAN_LINK_THREADS OFF)

option(BUILD_MERCURYCAN_TESTS "Build MercuryCAN tests" ON)
option(BUILD_MERCURYCAN_EXAMPLES "Build MercuryCAN examples" ON)

if(CMAKE_PRESET_NAME STREQUAL "mock")
    find_package(Threads REQUIRED)
    set(MERCURYCAN_LINK_THREADS ON)

    add_library(
        MercuryCAN
        src/driver/driverInterface.cpp 
        src/driver/mockDriver.cpp
        src/controller/transmitter.cpp 
        src/controller/receiver.cpp
    )

    target_compile_definitions(MercuryCAN PRIVATE CMAKE_DRIVER_NAME=MercuryCAN::Driver::MockDriver)
    target_link_libraries(MercuryCAN PUBLIC Threads::Threads)
elseif(CMAKE_PRESET_NAME STREQUAL "avr")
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
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/lib/avr-libstdcpp/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    )
    
    target_compile_definitions(MercuryCAN PRIVATE CMAKE_DRIVER_NAME=MercuryCAN::Driver::AvrDriver)
else()
    message(FATAL_ERROR "Unsupported target '${CMAKE_PRESET_NAME}'! Choose mock or avr.")
endif()

add_library(MercuryCAN::MercuryCAN ALIAS MercuryCAN)

target_compile_features(MercuryCAN PUBLIC cxx_std_23)
set_target_properties(MercuryCAN PROPERTIES
    EXPORT_NAME MercuryCAN
)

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

install(
    TARGETS MercuryCAN
    EXPORT MercuryCANTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY lib/avr-libstdcpp/include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(
    EXPORT MercuryCANTargets
    FILE MercuryCANTargets.cmake
    NAMESPACE MercuryCAN::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MercuryCAN
)

configure_package_config_file(
    res/cmake/MercuryCANConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/MercuryCANConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MercuryCAN
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/MercuryCANConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(
    FILES
    "${CMAKE_CURRENT_BINARY_DIR}/MercuryCANConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/MercuryCANConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MercuryCAN
)