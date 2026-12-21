/**
 * \file    main.cpp (tc_23_EmptyReceivePayload)
 * \brief   Tests receiving a zero-byte payload for an empty frame.
 *
 * The test injects a matching frame with a zero-byte payload into an empty
 * cyclic frame. It verifies the update flag and received notification, and
 * confirms that the mock receive trace preserves the empty payload.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <iostream>

static std::size_t receivedCount = 0;

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    constexpr uint16_t identifier = 0x230;
    MercuryCAN::Model::Runtime::CyclicFrame frame(identifier, 10);

    SignalSlot::MetaObject::connect(
        &frame, 
        &MercuryCAN::Model::Runtime::Frame::received,
        +[](uint32_t) { 
            receivedCount++; 
        }
    );

    MercuryCAN::Controller::Receiver rx;
    rx.addCyclicFrame(frame);

    const std::size_t initialRxCount = driver->rxTrace.size();

    driver->injectRxFrame(
        identifier, 
        nullptr, 
        0
    );

    if (!frame.getUpdateFlag()) {
        std::cerr << "Did not set the update flag!" << std::endl;
        return 1;
    }

    if (receivedCount != 1) {
        std::cerr << "Emitted receive incorrectly!" << std::endl;
        return 2;
    }

    if (driver->rxTrace.size() != initialRxCount + 1 ||
        driver->rxTrace.back().identifier != identifier ||
        !driver->rxTrace.back().payload.empty()
    ) {
        std::cerr << "Was not recorded correctly!" << std::endl;
        return 3;
    }

    return 0;
}
