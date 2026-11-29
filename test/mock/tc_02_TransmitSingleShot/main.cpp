/**
 * \file    main.cpp (tc_02_TransmitSingleShot)
 * \brief   Tests the Transmitter::sendFrame() method using mock driver class.
 *
 * The test firstly initializes a typical Frame, a Transmitter and get's the
 * singleton MockDriver class. Then the sendFrame() method is called.
 * Afterwards the identifier and payload are checked. If the message is sent 
 * correctly, the test returns successful - output to stderr if not.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/driver/mockDriver.hpp>
#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>
#include <MercuryCAN/model/runtime/signal.hpp>

#include <iostream>

namespace {

volatile uint16_t runtimeSignalData = 0;

constexpr MercuryCAN::Model::Runtime::Signal<volatile uint16_t> signalConfiguration(
    &runtimeSignalData
);

}

int main(int argc, char** argv) {
    if (signalConfiguration.getDataSize() != sizeof(uint16_t) ||
        signalConfiguration.getDataPtr() != &runtimeSignalData
    ) {
        std::cerr << "Signal configuration returned incorrect data!" << std::endl;
        return 8;
    }

    MercuryCAN::Driver::MockDriver* driver = static_cast<MercuryCAN::Driver::MockDriver*>(
        MercuryCAN::Driver::DriverInterface::getInstance()
    );
   
    MercuryCAN::Controller::Transmitter tx;

    constexpr uint16_t identifier = 0x100;
    volatile uint64_t testData = 0x0123456789abcdef;

    if (0 < driver->txTrace.size()) {
        std::cerr << "TX trace filled before message was sent!" << std::endl;
        return 1;
    }

    for (MercuryCAN::Driver::MockDriver::FrameEvent& event : driver->txTrace) {
        if (identifier == event.identifier) {
            std::cerr << "Identifier is already in TX trace!" << std::endl;
            return 2;
        }
    }
    
    MercuryCAN::Model::Runtime::Frame txFrame(
        identifier,
        &testData
    );

    tx.sendFrame(txFrame);

    if (0 == driver->txTrace.size()) {
        std::cerr << "No frame was sent!" << std::endl;
        return 3;
    } else if (1 < driver->txTrace.size()) {
        std::cerr << "More than one frame was sent!" << std::endl;
        return 4;
    }

    for (MercuryCAN::Driver::MockDriver::FrameEvent& event : driver->txTrace) {
        if (identifier != event.identifier) {
            std::cerr << "Wrong frame identifier was sent!" << std::endl;
            return 5;
        }

        if (sizeof(testData) != event.payload.size()) {
            std::cerr << "Wrong testData size was sent!" << std::endl;
            return 6;
        }

        for (std::size_t byte = 0; byte < sizeof(testData); byte++) {
            const uint8_t expectedByte = static_cast<uint8_t>(
                testData >> ((sizeof(testData) - 1 - byte) * 8)
            );

            if (expectedByte != event.payload[byte]) {
                std::cerr << "Wrong testData payload detected!" << std::endl;
                return 7;
            }
        }
    }

    return 0;
}