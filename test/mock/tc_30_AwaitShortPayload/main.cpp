/**
 * \file    main.cpp (tc_30_AwaitShortPayload)
 * \brief   Tests awaiting a frame whose incoming payload is too short.
 *
 * The test awaits a multibyte frame and injects only a single payload byte.
 * It verifies that the matching identifier completes the wait and sets the
 * update flag while the incomplete signal keeps its previous value.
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
#include <thread>

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    constexpr uint16_t identifier = 0x300;
    constexpr uint8_t shortPayload = 0x30;
    volatile uint16_t value = 0x1234;

    MercuryCAN::Model::Runtime::Frame frame(identifier, &value);
    MercuryCAN::Controller::Receiver rx;

    std::thread injector([&]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));

        driver->injectRxFrame(
            identifier, 
            &shortPayload, 
            sizeof(shortPayload)
        );
    });

    const bool received = rx.awaitFrame(frame, 40);
    injector.join();

    if (!received) {
        std::cerr << "Short matching payload did not complete!" << std::endl;
        return 1;
    }

    if (!frame.getUpdateFlag()) {
        std::cerr << "Short matching payload did not set the update flag!" << std::endl;
        return 2;
    }

    if (value != 0x1234) {
        std::cerr << "Short matching payload partially changed the signal!" << std::endl;
        return 3;
    }

    return 0;
}
