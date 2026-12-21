/**
 * \file    main.cpp (tc_28_ZeroTimeoutReceive)
 * \brief   Tests awaitFrame with a timeout of zero.
 *
 * The test initializes a frame with a set update flag and calls awaitFrame()
 * with a zero timeout. It verifies immediate completion, cleanup and clearing
 * of the flag without changing the payload value.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/model/runtime/frame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <iostream>

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    constexpr uint16_t identifier = 0x280;
    volatile uint8_t value = 0;

    MercuryCAN::Model::Runtime::Frame frame(
        identifier, 
        &value
    );

    frame.setUpdateFlag(true);

    MercuryCAN::Controller::Receiver rx;
    
    if (rx.awaitFrame(frame, 0)) {
        std::cerr << "Zero timeout unexpectedly received a frame!" << std::endl;
        return 1;
    }

    if (frame.getUpdateFlag()) {
        std::cerr << "Zero timeout did not clear the update flag!" << std::endl;
        return 2;
    }

    if (value != 0) {
        std::cerr << "Zero timeout changed the payload!" << std::endl;
        return 3;
    }

    return 0;
}
