cmake_minimum_required(VERSION 3.20)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR avr)

set(CMAKE_C_STANDARD 23)
set(CMAKE_CXX_STANDARD 23)

set(CMAKE_C_COMPILER avr-gcc)
set(CMAKE_CXX_COMPILER avr-g++)

set(MCU at90can128)
set(FRQ 16000000UL)

set(CMAKE_CXX_FLAGS "-mmcu=${MCU} -DF_CPU=${FRQ} -Ofast -Wall -fno-threadsafe-statics")
set(CMAKE_EXE_LINKER_FLAGS "-mmcu=${MCU}")

project(AT90CAN128_example LANGUAGES CXX)

include(FetchContent)

set(BUILD_MERCURYCAN_DRIVER AT90CAN)

FetchContent_Declare(
    MercuryCAN
    GIT_REPOSITORY https://github.com/Hessi02/MercuryCAN.git
    GIT_TAG main 
)

FetchContent_MakeAvailable(MercuryCAN)

add_executable(
    AT90CAN128_example.elf 
    main.cpp
)

target_link_libraries(
    AT90CAN128_example.elf PRIVATE
    MercuryCAN::MercuryCAN
)

add_custom_command(
    TARGET AT90CAN128_example.elf
    POST_BUILD
    COMMAND avr-objcopy
        -O ihex
        -R .eeprom
        $<TARGET_FILE:AT90CAN128_example.elf>
        ${CMAKE_BINARY_DIR}/AT90CAN128_example.hex
    COMMENT "Generating HEX file"
)

add_custom_command(
    TARGET AT90CAN128_example.elf
    POST_BUILD
    COMMAND avr-objcopy
        -O ihex
        -j .eeprom
        --change-section-lma .eeprom=0
        $<TARGET_FILE:AT90CAN128_example.elf>
        ${CMAKE_BINARY_DIR}/AT90CAN128_example.eep
    COMMENT "Generating EEPROM HEX"
)

