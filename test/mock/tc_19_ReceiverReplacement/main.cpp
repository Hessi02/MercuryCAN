/**
 * \file    main.cpp (tc_19_ReceiverReplacement)
 * \brief   Tests replacing the receiver registered with the mock driver.
 *
 * The test registers two different Receiver instances for separate cyclic
 * frames. It injects frames after replacement and verifies that only the
 * newly registered receiver receives and updates incoming data.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <iostream>

static std::size_t firstReceivedCount = 0;
static std::size_t secondReceivedCount = 0;

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    constexpr uint16_t firstIdentifier = 0x191;
    constexpr uint16_t secondIdentifier = 0x192;
    volatile uint8_t firstValue = 0;
    volatile uint8_t secondValue = 0;

    MercuryCAN::Model::Runtime::CyclicFrame firstFrame(
        firstIdentifier, 
        10,
        &firstValue
    );

    MercuryCAN::Model::Runtime::CyclicFrame secondFrame(
        secondIdentifier, 
        10,
        &secondValue
    );

    SignalSlot::MetaObject::connect(
        &firstFrame, 
        &MercuryCAN::Model::Runtime::Frame::received,
        +[](uint32_t) { 
            firstReceivedCount++; 
        }
    );

    SignalSlot::MetaObject::connect(
        &secondFrame, 
        &MercuryCAN::Model::Runtime::Frame::received,
        +[](uint32_t) { 
            secondReceivedCount++; 
        }
    );

    MercuryCAN::Controller::Receiver firstReceiver;
    firstReceiver.addCyclicFrame(firstFrame);

    MercuryCAN::Controller::Receiver secondReceiver;
    secondReceiver.addCyclicFrame(secondFrame);

    constexpr uint8_t firstPayload = 0x91;

    driver->injectRxFrame(
        firstIdentifier, 
        &firstPayload, 
        sizeof(firstPayload)
    );

    if (firstValue != 0 || 
        firstFrame.getUpdateFlag() ||
        firstReceivedCount != 0
    ) {
        std::cerr << "Still received the old frame!" << std::endl;
        return 1;
    }

    constexpr uint8_t secondPayload = 0x92;

    driver->injectRxFrame(
        secondIdentifier, 
        &secondPayload,
        sizeof(secondPayload)
    );

    if (secondValue != secondPayload || 
        !secondFrame.getUpdateFlag() ||
        secondReceivedCount != 1
    ) {
        std::cerr << "Did not process the new frame!" << std::endl;
        return 2;
    }

    if (firstReceivedCount != 0) {
        std::cerr << "Unexpectedly emitted a receive notification!" << std::endl;
        return 3;
    }

    return 0;
}
