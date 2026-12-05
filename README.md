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

## CMake integration

MercuryCAN can be integrated into another CMake project in the following ways.
In both build variants, link the imported target `MercuryCAN::MercuryCAN`; include paths,
C++23 and, for the Mock driver, the thread dependency are provided automatically.

### 1. Add the source directory

For a locally available checkout, add the MercuryCAN directory to the parent project:

```cmake
set(DRIVER_SYS "AT90CAN128" CACHE STRING "CAN driver system")
set(BUILD_MERCURYCAN_TESTS OFF CACHE BOOL "Build MercuryCAN tests")
set(BUILD_MERCURYCAN_EXAMPLES OFF CACHE BOOL "Build MercuryCAN examples")

add_subdirectory(path/to/MercuryCAN)

add_executable(my_application main.cpp)
target_link_libraries(my_application PRIVATE MercuryCAN::MercuryCAN)
```

Use `DRIVER_SYS=Mock` for host builds and tests or `DRIVER_SYS=AT90CAN128`
for an AVR toolchain build.

### 2. Download the source with FetchContent

When the dependency should be downloaded and built by CMake:

```cmake
include(FetchContent)

FetchContent_Declare(
    MercuryCAN
    GIT_REPOSITORY https://github.com/Hessi02/MercuryCAN.git
    GIT_TAG main
)

set(BUILD_MERCURYCAN_TESTS OFF CACHE BOOL "")
set(BUILD_MERCURYCAN_EXAMPLES OFF CACHE BOOL "")
FetchContent_MakeAvailable(MercuryCAN)

add_executable(my_application main.cpp)
target_link_libraries(my_application PRIVATE MercuryCAN::MercuryCAN)
```

Replace `GIT_TAG main` with a released tag or commit for reproducible builds.

### 3. Install and find the package

MercuryCAN can be built and installed first:

```bash
cmake --fresh -S . -B build -DDRIVER_SYS=AT90CAN128 \
    -DBUILD_MERCURYCAN_TESTS=OFF \
    -DBUILD_MERCURYCAN_EXAMPLES=OFF
cmake --build build
cmake --install build --prefix /desired/install/prefix
```

The consuming project locates the installation with `find_package`:

```cmake
cmake_minimum_required(VERSION 3.20)
project(MyApplication LANGUAGES CXX)

find_package(MercuryCAN REQUIRED)

add_executable(my_application main.cpp)
target_link_libraries(my_application PRIVATE MercuryCAN::MercuryCAN)
```

Configure the consumer with the install prefix if it is not in a standard location:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/desired/install/prefix
cmake --build build
```