# MercuryCAN
An easy-to-use C++23 CAN library optimized for the AT90CAN128 microcontroller.

<p align="center">
    <img src="res/icons/logo.png" alt="MercuryCAN" width="180">
</p>

## Project Structure

```
MercuryCAN/
├── CMakeLists.txt              # Library target configuration
├── CMakePresets.json           # Mock and AVR build presets
├── bin/                        # Generated build output
├── example/                    # Example applications
├── include/                    # Public headers
├── lib/                        # External dependencies
├── res/                        # Assets and resources
├── src/                        # Library implementation
├── test/                       # Mock driver test cases
└── .github/workflows/          # Continuous integration workflows
```

## Library Usage

MercuryCAN uses an application-owned model and controller-based CAN access. A `Frame` or `CyclicFrame` connects a CAN identifier, payload length and if applicable cycle time to variables in the application, while `Receiver` and `Transmitter` handle incoming and outgoing frames. The selected `DriverInterface` implementation provides the hardware, timer and power-management operations used by the controllers. The `Frame` instances can be used in single-shot routines, with both blocking and non-blocking options available.

The example below uses the usage of the runtime model. It receives a cyclic frame, updates a process with the received data, and transmits an cyclic output frame together with a cyclic status frame:

```cpp
#include "system.hpp"

#include <MercuryCAN.hpp>

static volatile unsigned char aliveCounter = 0;
static volatile unsigned char systemActive = 0;

int main(void) {
    System ltiSystem;

    MercuryCAN::Controller::Receiver rx;
    MercuryCAN::Controller::Transmitter tx;

    MercuryCAN::Model::Runtime::CyclicFrame inputFrame(
        0x01,
        1,
        &ltiSystem.input
    );    

    MercuryCAN::Model::Runtime::CyclicFrame outputFrame(
        0x02,
        1,
        &ltiSystem.output
    );

    MercuryCAN::Model::Runtime::CyclicFrame statusFrame(
        0x03,
        100,
        &systemActive,
        &aliveCounter
    );

    MercuryCAN::Driver::DriverInterface* driver = 
        MercuryCAN::Driver::DriverInterface::getInstance();
    
    SignalSlot::MetaObject::connect(
        driver,
        &MercuryCAN::Driver::DriverInterface::postTick,
        &ltiSystem,
        &System::process
    ); 
    
    SignalSlot::MetaObject::connect(
        &statusFrame,
        &MercuryCAN::Model::Runtime::CyclicFrame::sent,
        +[](uint32_t) {
            systemActive = 1;
            aliveCounter += 1;               
        }
    );

    rx.addCyclicFrame(inputFrame);
    tx.addCyclicFrame(outputFrame);
    tx.addCyclicFrame(statusFrame);

    driver->enterIdleSleep();
}
```

In the future, a DBC parser is to be added, along with an interaction layer to serve as a user access point.

## CMake Integration

Integrating this library via CMake is relatively straightforward. It is recommended to consider using 'FetchContent'. Alternatively, local integration is also possible. An example CMake configuration for your project might look like this:

```cmake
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

project(MyApplication LANGUAGES CXX)

include(FetchContent)

set(BUILD_MERCURYCAN_DRIVER AT90CAN)

FetchContent_Declare(
    MercuryCAN
    GIT_REPOSITORY https://github.com/Hessi02/MercuryCAN.git
    GIT_TAG main 
)

FetchContent_MakeAvailable(MercuryCAN)

add_executable(
    MyApplication.elf 
    src/main.cpp
)

target_link_libraries(
    MyApplication.elf PRIVATE
    MercuryCAN::MercuryCAN
)
```

It should be noted that the configuration before `project()` must be adapted to your project and, ideally, moved into a toolchain file.
