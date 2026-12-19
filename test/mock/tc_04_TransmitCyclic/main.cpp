/**
 * \file    main.cpp (tc_04_TransmitCyclic)
 * \brief   Tests the number of transmissions produced by one cyclic frame.
 *
 * The test initializes a cyclic frame with a 10 ms cycle time and advances the
 * transmitter through 100 deterministic cycles. The mock driver's TX trace must 
 * contain exactly ten transmissions for the registered frame.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/driver/mockDriver.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

#include <iostream>

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    constexpr uint16_t cycleTimeMs = 10;
    constexpr std::size_t expectedCycleCount = 100;

    constexpr uint16_t identifier = 0x123;
    volatile uint8_t byteToTransmit = 0x11;

    MercuryCAN::Model::Runtime::CyclicFrame frame(
        identifier, 
        cycleTimeMs,
        &byteToTransmit
    );

    MercuryCAN::Controller::Transmitter tx;
    driver->stopTxTimer();
    
    const std::size_t initialTxCount = driver->txTrace.size();
    
    tx.addCyclicFrame(frame);

    for (std::size_t cycle = 0; cycle < expectedCycleCount; cycle++)
        MercuryCAN::Controller::Transmitter::processTransmitCycle();

    if (driver->txTrace.size() - initialTxCount != 10) {
        std::cerr << "Frame's transmit count is invalid!" << std::endl;
        return 1;
    }

    return 0;
}