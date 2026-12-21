/**
 * \file    main.cpp (tc_24_AwaitWrongIdentifier)
 * \brief   Tests that awaitFrame ignores frames with another identifier.
 *
 * The test starts an awaitFrame() wait and injects an unrelated frame first.
 * It verifies that the wrong payload does not update the waited frame, then
 * injects the matching identifier and checks successful completion.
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

    constexpr uint16_t awaitedIdentifier = 0x240;
    constexpr uint16_t wrongIdentifier = 0x241;
    constexpr uint8_t wrongPayload = 0x24;
    constexpr uint8_t matchingPayload = 0x42;
    volatile uint8_t value = 0;

    MercuryCAN::Model::Runtime::Frame frame(
        awaitedIdentifier, 
        &value
    );

    MercuryCAN::Controller::Receiver rx;

    std::thread injector([&]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        
        driver->injectRxFrame(
            wrongIdentifier, 
            &wrongPayload,
            sizeof(wrongPayload)
        );

        std::this_thread::sleep_for(std::chrono::milliseconds(20));

        driver->injectRxFrame(
            awaitedIdentifier, 
            &matchingPayload,
            sizeof(matchingPayload)
        );
    });

    rx.awaitFrame(frame);
    injector.join();

    if (value != matchingPayload) {
        std::cerr << "awaitFrame retained incorrect payload data!" << std::endl;
        return 1;
    }

    if (!frame.getUpdateFlag()) {
        std::cerr << "Matching frame did not complete awaitFrame!" << std::endl;
        return 2;
    }

    if (2 != driver->rxTrace.size() || wrongPayload == value ||
        driver->rxTrace.front().identifier != wrongIdentifier ||
        driver->rxTrace.back().identifier != awaitedIdentifier
    ) {
        std::cerr << "Observed the wrong receive sequence!" << std::endl;
        return 3;
    }

    return 0;
}