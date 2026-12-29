/**
 * \file    main.cpp (tc_08_ReceiveMultiplePayloadSegments)
 * \brief   Tests applying a received payload to multiple payload segments.
 *
 * This testcase checks whether a received message applies the payload to the
 * contained payload segments correctly. Each byte needs to map to the correct
 * payload segment.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <iostream>

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    constexpr uint16_t identifier = 0x345;
    volatile uint16_t firstPayloadSegment = 0;
    volatile uint32_t secondPayloadSegment = 0;

    MercuryCAN::Model::Runtime::CyclicFrame rxFrame(
        identifier, 
        10, 
        &firstPayloadSegment,
        &secondPayloadSegment
    );

    MercuryCAN::Controller::Receiver rx;
    rx.addCyclicFrame(rxFrame);

    constexpr uint8_t payload[] = {0x12, 0x34, 0x89, 0xab, 0xcd, 0xef};

    driver->injectRxFrame(
        identifier, 
        payload, 
        sizeof(payload)
    );

    if (0x1234 != firstPayloadSegment ||
        0x89abcdef != secondPayloadSegment
    ) {
        std::cerr << "Received payload was not split correctly!" << std::endl;
        return 1;
    }

    if (sizeof(payload) != rxFrame.getPayloadSize()) {
        std::cerr << "Frame reported an incorrect payload size!" << std::endl;
        return 2;
    }

    if (!rxFrame.getUpdateFlag()) {
        std::cerr << "Received message did not set update flag!" << std::endl;
        return 3;
    }

    if (1 != driver->rxTrace.size() ||
        identifier != driver->rxTrace.front().identifier ||
        sizeof(payload) != driver->rxTrace.front().payload.size()
    ) {
        std::cerr << "Mock driver did not record frame correctly!" << std::endl;
        return 4;
    }

    return 0;
}
