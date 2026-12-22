cmake_minimum_required(VERSION 3.20)

project(MercuryCAN VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if(PROJECT_IS_TOP_LEVEL)
    set(MERCURYCAN_TESTS_DEFAULT ON)
    set(MERCURYCAN_EXAMPLES_DEFAULT ON)
else()
    set(MERCURYCAN_TESTS_DEFAULT OFF)
    set(MERCURYCAN_EXAMPLES_DEFAULT OFF)
endif()

option(BUILD_MERCURYCAN_TESTS "Build MercuryCAN tests" ${MERCURYCAN_TESTS_DEFAULT})
option(BUILD_MERCURYCAN_EXAMPLES "Build MercuryCAN examples" ${MERCURYCAN_EXAMPLES_DEFAULT})

add_library(
    MercuryCAN
    src/driver/driverInterface.cpp 
    src/controller/transmitter.cpp 
    src/controller/receiver.cpp
)

add_library(MercuryCAN::MercuryCAN ALIAS MercuryCAN)

target_compile_features(MercuryCAN PUBLIC cxx_std_23)

message("[${BUILD_MERCURYCAN_DRIVER}] Starting custom setup for target." )

if (BUILD_MERCURYCAN_DRIVER STREQUAL "avr")
	message("[${BUILD_MERCURYCAN_DRIVER}] Configuring mock driver source for target." )
	
	target_compile_definitions(
		MercuryCAN PUBLIC 
		"-D__MERCURYCAN_USE_AT90CAN_DRIVER"
	)

	target_sources(
		MercuryCAN PRIVATE
		src/driver/at90can/driver.cpp
	)

    message("[${BUILD_MERCURYCAN_DRIVER}] Including avr-libstcpp to enable STL support." )
    
    set(
        AVR_LIBSTDCPP_DIR 
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/avr-libstdcpp
    )

    set(
        AVR_LIBSTDCPP_INCLUDE_DIR
        "${AVR_LIBSTDCPP_DIR}/include"
    )

    file(
        GLOB AVR_LIBSTDCPP_SOURCES
        CONFIGURE_DEPENDS
        "${AVR_LIBSTDCPP_DIR}/src/*.cc"
    )

    file(
        GLOB AVR_LIBSTDCPP_RUNTIME_SOURCES
        CONFIGURE_DEPENDS
        "${AVR_LIBSTDCPP_DIR}/runtime/*.cpp"
    )
        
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
elseif (BUILD_MERCURYCAN_DRIVER STREQUAL "posix")
	message("[${BUILD_MERCURYCAN_DRIVER}] Configuring mock driver source for target." )
	
	target_compile_definitions(
		MercuryCAN PUBLIC 
		"-D__MERCURYCAN_USE_POSIX_DRIVER"
	)

	target_sources(
		MercuryCAN PRIVATE
    	src/driver/posix/driver.cpp
	)
    
	target_compile_definitions(
        MercuryCAN PRIVATE 
        CMAKE_DRIVER_NAME=MercuryCAN::Driver::PosixDriver
    )

elseif (BUILD_MERCURYCAN_DRIVER STREQUAL "mock")
	message("[${BUILD_MERCURYCAN_DRIVER}] Linking Threads::Threads to target build." )
    
    find_package(Threads REQUIRED)
    
    target_compile_definitions(
        MercuryCAN PRIVATE 
        CMAKE_DRIVER_NAME=MercuryCAN::Driver::MockDriver
    )

    target_link_libraries(
        MercuryCAN PUBLIC 
        Threads::Threads
    )
	
	message("[${BUILD_MERCURYCAN_DRIVER}] Configuring mock driver source for target." )
	
	target_compile_definitions(
		MercuryCAN PUBLIC 
		"-D__MERCURYCAN_USE_MOCK_DRIVER"
	)

	target_sources(
		MercuryCAN PRIVATE
    	src/driver/mock/driver.cpp
	)
endif()

target_include_directories(
    MercuryCAN PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)

install(
    TARGETS MercuryCAN
    EXPORT MercuryCANTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(
    DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(
    EXPORT MercuryCANTargets
    FILE MercuryCANTargets.cmake
    NAMESPACE MercuryCAN::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MercuryCAN
)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/res/cmake/MercuryCANConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/MercuryCANConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MercuryCAN
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/MercuryCANConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(
    FILES
    ${CMAKE_CURRENT_BINARY_DIR}/MercuryCANConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/MercuryCANConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MercuryCAN
)

if(BUILD_MERCURYCAN_TESTS)
    include(CTest)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/test)
endif()

if(BUILD_MERCURYCAN_EXAMPLES)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/example)
endif()
