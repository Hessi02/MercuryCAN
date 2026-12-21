/**
 * \file    main.cpp (tc_17_DifferentCycleSchedule)
 * \brief   Tests two cyclic frames with different cycle intervals.
 *
 * The test processes both frames in one common schedule window and checks the
 * number and identifier of every transmission. It verifies that each frame is
 * emitted exactly according to its configured cycle time.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <iostream>

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    MercuryCAN::Controller::Transmitter tx;
    driver->stopTxTimer();

    constexpr uint16_t fastIdentifier = 0x171;
    constexpr uint16_t slowIdentifier = 0x172;

    constexpr uint16_t fastCycle = 2;
    constexpr uint16_t slowCycle = 3;

    volatile uint8_t fastValue = 0x71;
    volatile uint8_t slowValue = 0x72;

    MercuryCAN::Model::Runtime::CyclicFrame fastFrame(
        fastIdentifier, 
        fastCycle,                                              
        &fastValue
    );

    MercuryCAN::Model::Runtime::CyclicFrame slowFrame(
        slowIdentifier, 
        slowCycle,
        &slowValue
    );

    tx.addCyclicFrame(slowFrame);
    tx.addCyclicFrame(fastFrame);

    const std::size_t initialTxCount = driver->txTrace.size();

    for (std::size_t i = 0; i < 6; i++)
        MercuryCAN::Controller::Transmitter::processTransmitCycle();

    constexpr std::size_t expectedTxCount = 5;

    if (initialTxCount + expectedTxCount != driver->txTrace.size()) {
        std::cerr << "Mixed intervals emitted an invalid frame count!" << std::endl;
        return 1;
    }

    std::size_t fastTxCount = 0;
    std::size_t slowTxCount = 0;

    for (std::size_t i = initialTxCount; i < driver->txTrace.size(); i++) {
        const MercuryCAN::Driver::MockDriver::FrameEvent& event =
            driver->txTrace[i];

        if (event.identifier == fastIdentifier) {
            fastTxCount++;

            if (event.payload.size() != 1 ||
                event.payload.front() != fastValue
            ) {
                std::cerr << "Fast frame contained invalid payload!" << std::endl;
                return 2;
            }
        } else if (event.identifier == slowIdentifier) {
            slowTxCount++;

            if (event.payload.size() != 1 ||
                event.payload.front() != slowValue
            ) {
                std::cerr << "Slow frame contained invalid payload!" << std::endl;
                return 3;
            }
        } else {
            std::cerr << "Mixed schedule transmitted unknown identifier!" << std::endl;
            return 4;
        }
    }

    if (fastTxCount != 3 || slowTxCount != 2) {
        std::cerr << "Frames did not follow individual cycles!" << std::endl;
        return 5;
    }

    return 0;
}
