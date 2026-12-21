/**
 * \file    main.cpp (tc_14_PreSendPayloadMutation)
 * \brief   Tests that cyclic payload changes in preSend are transmitted.
 *
 * The test connects to a cyclic frame's preSend signal and updates the 
 * referenced payload immediately before transmission. It advances several
 * deterministic cycles and verifies that each recorded payload contains the
 * value selected by the latest preSend callback.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <iostream>

static volatile uint8_t* payloadToUpdate = nullptr;
static std::size_t preSendCount = 0;

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    MercuryCAN::Controller::Transmitter tx;
    driver->stopTxTimer();

    constexpr uint16_t identifier = 0x514;
    constexpr uint16_t cycleTime = 3;
    volatile uint8_t value = 0x10;

    payloadToUpdate = &value;

    MercuryCAN::Model::Runtime::CyclicFrame frame(
        identifier, 
        cycleTime,                                          
        &value
    );

    SignalSlot::MetaObject::connect(
        &frame, 
        &MercuryCAN::Model::Runtime::Frame::preSend, 
        +[](uint32_t) {
            preSendCount++;
            *payloadToUpdate = static_cast<uint8_t>(0x30 + preSendCount);
        }
    );

    tx.addCyclicFrame(frame);

    const std::size_t initialTxCount = driver->txTrace.size();
    
    for (std::size_t i = 0; i < 6; i++)
        MercuryCAN::Controller::Transmitter::processTransmitCycle();

    if (initialTxCount + 2 != driver->txTrace.size()) {
        std::cerr << "Recorded an invalid frame count!" << std::endl;
        return 1;
    }

    if (2 != preSendCount) {
        std::cerr << "Not emitted exactly for due cycles!" << std::endl;
        return 2;
    }

    constexpr uint8_t firstExpected = 0x31;
    constexpr uint8_t secondExpected = 0x32;

    const MercuryCAN::Driver::MockDriver::FrameEvent& first =
        driver->txTrace[initialTxCount];
    
        const MercuryCAN::Driver::MockDriver::FrameEvent& second =
        driver->txTrace[initialTxCount + 1];

    if (first.identifier != identifier || 
        first.payload.size() != 1 ||
        first.payload.front() != firstExpected
    ) {
        std::cerr << "First transmission did not use payload!" << std::endl;
        return 3;
    }

    if (second.identifier != identifier || 
        second.payload.size() != 1 ||
        second.payload.front() != secondExpected
    ) {
        std::cerr << "Second transmission did not use payload!" << std::endl;
        return 4;
    }

    return 0;
}
