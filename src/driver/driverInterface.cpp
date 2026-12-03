/**
 * \file    driver.cpp
 * \brief   Provides the configured CAN driver instance.
 *
 * DriverInterface::getInstance() owns and returns the single driver instance
 * used by the controllers. The build configuration selects the implementation
 * through __DRIVER_SYS. The returned pointer is non-owning, and the
 * function-local static instance remains available for the lifetime of the
 * program.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/driver/driverInterface.hpp>

#include <MercuryCAN/controller/receiver.hpp>

#define DRIVER_SYS_AT90CAN128 1
#define DRIVER_SYS_MOCK 2
#define DRIVER_SYS_SOCKETCAN 3

#ifndef __DRIVER_SYS
    #error "__DRIVER_SYS must select a supported driver system"
#elif __DRIVER_SYS == DRIVER_SYS_MOCK
    #include <MercuryCAN/driver/mockDriver.hpp>
#elif __DRIVER_SYS == DRIVER_SYS_AT90CAN128
    #include <MercuryCAN/driver/avrDriver.hpp>
#elif __DRIVER_SYS == DRIVER_SYS_SOCKETCAN
    #error "The SocketCAN driver system is recognized but not implemented"
#else
    #error "Unsupported __DRIVER_SYS value"
#endif

MercuryCAN::Driver::DriverInterface* MercuryCAN::Driver::DriverInterface::getInstance(void) {
#if __DRIVER_SYS == DRIVER_SYS_MOCK
    static MercuryCAN::Driver::MockDriver driver;
#elif __DRIVER_SYS == DRIVER_SYS_AT90CAN128
    static MercuryCAN::Driver::AvrDriver driver;
#endif
    return &driver;
}

void MercuryCAN::Driver::DriverInterface::preTick(uint32_t tickCountMs) {
    executeAllCallbacks(this, &DriverInterface::preTick, tickCountMs);
}

void MercuryCAN::Driver::DriverInterface::postTick(uint32_t tickCountMs) {
    executeAllCallbacks(this, &DriverInterface::postTick, tickCountMs);
}

void MercuryCAN::Driver::DriverInterface::forwardReceiveFrame(
    const uint16_t& identifier,
    const uint8_t* data,
    const std::size_t& payloadLength
) {
    if (_receiver)
        _receiver->processRxData(identifier, data, payloadLength);
}

void MercuryCAN::Driver::DriverInterface::setReceiverInstance(
    MercuryCAN::Controller::Receiver* recv
) {
    _receiver = recv;
}

uint32_t MercuryCAN::Driver::DriverInterface::getTickCountMs(void) const {
    return _tickCountMs;
}

void MercuryCAN::Driver::DriverInterface::incrementTickCountMs(void) {
    _tickCountMs++;
}