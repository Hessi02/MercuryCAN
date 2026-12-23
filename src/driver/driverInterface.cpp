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

#if defined(__MERCURYCAN_USE_AT90CAN_DRIVER)

#include "at90can/driver.hpp"

#elif defined(__MERCURYCAN_USE_SOCKETCAN_DRIVER)

#include "socketcan/driver.hpp"

#elif defined(__MERCURYCAN_USE_MOCK_DRIVER)

#include "mock/driver.hpp"

#endif


class CMAKE_DRIVER_CLASS;

MercuryCAN::Driver::DriverInterface* MercuryCAN::Driver::DriverInterface::getInstance(void) {
    static __MERCURYCAN_DRIVER_CLASS driver;   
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
