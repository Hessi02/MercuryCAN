/**
 * \file    main.cpp (tc_22_EmptyCyclicPayload)
 * \brief   Tests cyclic transmission of a zero-byte payload.
 *
 * The test registers a CyclicFrame without payload segment references and advances
 * several deterministic cycles. It verifies schedule behavior and checks that
 * every trace event contains the identifier and an empty payload.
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

    constexpr uint16_t identifier = 0x220;
    MercuryCAN::Model::Runtime::CyclicFrame frame(identifier, 4);

    tx.addCyclicFrame(frame);

    const std::size_t initialTxCount = driver->txTrace.size();

    for (std::size_t cycle = 0; cycle < 8; cycle++)
        MercuryCAN::Controller::Transmitter::processTransmitCycle();

    if (initialTxCount + 2 != driver->txTrace.size()) {
        std::cerr << "Transmitted at an invalid count!" << std::endl;
        return 1;
    }

    for (std::size_t i = initialTxCount; i < driver->txTrace.size(); i++) {
        const MercuryCAN::Driver::MockDriver::FrameEvent& event =
            driver->txTrace[i];

        if (event.identifier != identifier || !event.payload.empty()) {
            std::cerr << "Contained invalid trace data!" << std::endl;
            return 2;
        }
    }

    return 0;
}
