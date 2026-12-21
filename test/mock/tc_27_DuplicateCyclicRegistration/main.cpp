/**
 * \file    main.cpp (tc_27_DuplicateCyclicRegistration)
 * \brief   Tests registering the same cyclic frame more than once.
 *
 * The test registers the same CyclicFrame twice and advances one due cycle.
 * It verifies that duplicate scheduler entries produce duplicate transmissions
 * and invoke preSend and sent for every registered entry.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <iostream>

static std::size_t preSendCount = 0;
static std::size_t sentCount = 0;

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    MercuryCAN::Controller::Transmitter tx;
    driver->stopTxTimer();

    constexpr uint16_t identifier = 0x270;
    volatile uint8_t value = 0x27;

    MercuryCAN::Model::Runtime::CyclicFrame frame(
        identifier, 
        1, 
        &value
    );

    SignalSlot::MetaObject::connect(
        &frame, 
        &MercuryCAN::Model::Runtime::Frame::preSend,
        +[](uint32_t) { 
            preSendCount++; 
        }
    );

    SignalSlot::MetaObject::connect(
        &frame, 
        &MercuryCAN::Model::Runtime::Frame::sent,
        +[](uint32_t) { 
            sentCount++; 
        }
    );

    tx.addCyclicFrame(frame);
    tx.addCyclicFrame(frame);

    if (tx.getFrameCount() != 2) {
        std::cerr << "Registration did not add both entries!" << std::endl;
        return 1;
    }

    const std::size_t initialTxCount = driver->txTrace.size();
    
    MercuryCAN::Controller::Transmitter::processTransmitCycle();

    if (driver->txTrace.size() != initialTxCount + 2) {
        std::cerr << "Did not transmit twice!" << std::endl;
        return 2;
    }

    if (preSendCount != 2 || sentCount != 2) {
        std::cerr << "Emitted notifications incorrectly!" << std::endl;
        return 3;
    }

    for (std::size_t i = initialTxCount; i < driver->txTrace.size(); i++) {
        const MercuryCAN::Driver::MockDriver::FrameEvent& event =
            driver->txTrace[i];

        if (event.identifier != identifier || 
            event.payload.size() != 1 ||
            event.payload.front() != value
        ) {
            std::cerr << "Transmitted invalid data!" << std::endl;
            return 4;
        }
    }

    return 0;
}
