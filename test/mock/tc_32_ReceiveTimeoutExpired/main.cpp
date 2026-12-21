/**
 * \file    main.cpp (tc_32_ReceiveTimeoutExpired)
 * \brief   Tests that awaitFrame() expires and clears an update flag.
 *
 * The test starts a timed receive wait without injecting a matching frame.
 * It verifies elapsed wall-clock time, false return value and clearing of the
 * frame update flag after the requested timeout expires.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/model/runtime/frame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <chrono>
#include <iostream>

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    constexpr uint16_t identifier = 0x320;
    constexpr uint32_t timeoutMs = 30;
    volatile uint8_t value = 0;

    MercuryCAN::Model::Runtime::Frame frame(
        identifier, 
        &value
    );

    frame.setUpdateFlag(true);

    MercuryCAN::Controller::Receiver rx;
    const auto start = std::chrono::steady_clock::now();

    if (rx.awaitFrame(frame, timeoutMs)) {
        std::cerr << "awaitFrame succeeded without a receive!" << std::endl;
        return 1;
    }

    const auto elapsed = std::chrono::steady_clock::now() - start;
    
    if (elapsed < std::chrono::milliseconds(timeoutMs)) {
        std::cerr << "awaitFrame returned before the timeout!" << std::endl;
        return 2;
    }

    if (frame.getUpdateFlag()) {
        std::cerr << "Expired wait left the update flag set!" << std::endl;
        return 3;
    }

    return 0;
}
