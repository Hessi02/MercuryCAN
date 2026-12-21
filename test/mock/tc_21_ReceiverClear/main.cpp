/**
 * \file    main.cpp (tc_21_ReceiverClear)
 * \brief   Tests clearing the receiver and removing receive registration.
 *
 * The test clears the receiver registered with the mock driver and injects a
 * matching frame. It verifies that no payload or update flag changes, then
 * restores the receiver and confirms normal receive processing resumes.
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

    constexpr uint16_t identifier = 0x211;
    volatile uint8_t value = 0;

    MercuryCAN::Model::Runtime::CyclicFrame frame(
        identifier, 
        10, 
        &value
    );

    MercuryCAN::Controller::Receiver rx;
    rx.addCyclicFrame(frame);

    driver->setReceiverInstance(nullptr);

    constexpr uint8_t ignoredPayload = 0x21;
    const std::size_t initialRxCount = driver->rxTrace.size();

    driver->injectRxFrame(
        identifier, 
        &ignoredPayload, 
        sizeof(ignoredPayload)
    );

    if (value != 0 || frame.getUpdateFlag() ||
        driver->rxTrace.size() != initialRxCount + 1) {
        std::cerr << "Changed frame state or lost the trace!" << std::endl;
        return 1;
    }

    driver->setReceiverInstance(&rx);
    driver->removeRxFrame(identifier);

    constexpr uint8_t acceptedPayload = 0x22;

    driver->injectRxFrame(
        identifier, 
        &acceptedPayload,
        sizeof(acceptedPayload)
    );

    if (value != acceptedPayload || !frame.getUpdateFlag()) {
        std::cerr << "Did not resume processing after restored!" << std::endl;
        return 2;
    }

    return 0;
}
