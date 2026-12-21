/**
 * \file    main.cpp (tc_26_SentPayloadMutation)
 * \brief   Tests payload mutation after transmission in sent.
 *
 * The test changes the referenced payload from the sent callback after a frame
 * has been recorded. It verifies that the existing TX trace event stays
 * unchanged and that the mutation appears only in the following cycle.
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
static std::size_t sentCount = 0;

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    MercuryCAN::Controller::Transmitter tx;
    driver->stopTxTimer();

    constexpr uint16_t identifier = 0x260;
    volatile uint8_t value = 0x60;
    payloadToUpdate = &value;

    MercuryCAN::Model::Runtime::CyclicFrame frame(
        identifier, 
        2, 
        &value
    );

    SignalSlot::MetaObject::connect(
        &frame, 
        &MercuryCAN::Model::Runtime::Frame::sent, 
        +[](uint32_t) {
            sentCount++;
            *payloadToUpdate = static_cast<uint8_t>(0x60 + sentCount);
        }
    );

    tx.addCyclicFrame(frame);

    const std::size_t initialTxCount = driver->txTrace.size();

    for (std::size_t i = 0; i< 4; i++)
        MercuryCAN::Controller::Transmitter::processTransmitCycle();

    if (initialTxCount + 2 != driver->txTrace.size()) {
        std::cerr << "Recorded an invalid frame count!" << std::endl;
        return 1;
    }

    const MercuryCAN::Driver::MockDriver::FrameEvent& first =
        driver->txTrace[initialTxCount];

    const MercuryCAN::Driver::MockDriver::FrameEvent& second =
        driver->txTrace[initialTxCount + 1];

    if (first.identifier != identifier || 
        first.payload.size() != 1 ||
        first.payload.front() != 0x60
    ) {
        std::cerr << "Mutated an already captured frame!" << std::endl;
        return 2;
    }

    if (second.identifier != identifier || 
        second.payload.size() != 1 ||
        second.payload.front() != 0x61
    ) {
        std::cerr << "Mutation did not affect the next cycle!" << std::endl;
        return 3;
    }

    return 0;
}
