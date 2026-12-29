/**
 * \file    main.cpp (tc_05_TransmitMultiplePayloadSegments)
 * \brief   Tests serialization and transmission of multiple payload segments.
 *
 * This testcase checks whether multiple payload segments in a frame are
 * transmitted correctly. The test checks for the correct identifier and
 * payload. If an error occurs, the information is printed to stderr.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/model/runtime/frame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <array>
#include <iostream>

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    MercuryCAN::Controller::Transmitter tx;

    constexpr uint16_t identifier = 0x321;
    volatile uint16_t firstPayloadSegment = 0x1234;
    volatile uint32_t secondPayloadSegment = 0x89abcdef;

    MercuryCAN::Model::Runtime::Frame frame(
        identifier, 
        &firstPayloadSegment,
        &secondPayloadSegment
    );

    tx.sendFrame(frame);

    constexpr std::array<uint8_t, 6> expectedPayload{0x12, 0x34, 0x89,
                                                     0xab, 0xcd, 0xef};

    if (1 != driver->txTrace.size()) {
        std::cerr << "Expected exactly one transmitted frame!" << std::endl;
        return 1;
    }

    const MercuryCAN::Driver::MockDriver::FrameEvent &event =
        driver->txTrace.front();

    if (identifier != event.identifier) {
        std::cerr << "Transmitted frame has the wrong identifier!" << std::endl;
        return 2;
    }

    if (event.payload.size() != expectedPayload.size()) {
        std::cerr << "Transmitted payload has the wrong size!" << std::endl;
        return 3;
    }

    for (std::size_t i = 0; i < expectedPayload.size(); i++) {
        if (event.payload[i] != expectedPayload[i]) {
            std::cerr << "Transmitted payload has incorrect data!" << std::endl;
            return 4;
        }
    }

    return 0;
}
