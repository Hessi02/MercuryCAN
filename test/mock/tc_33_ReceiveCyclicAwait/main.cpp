/**
 * \file    main.cpp (tc_33_ReceiveCyclicAwait)
 * \brief   Tests awaiting a frame that is also registered as cyclic.
 *
 * The test registers a CyclicFrame for reception and starts awaitFrame() on the
 * same frame. It injects a matching payload and verifies that both cyclic
 * processing and the synchronous wait observe the received value.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <chrono>
#include <iostream>
#include <thread>

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    constexpr uint16_t identifier = 0x330;
    constexpr uint8_t receivedByte = 0x33;
    volatile uint8_t value = 0;
    
    MercuryCAN::Model::Runtime::CyclicFrame frame(
        identifier, 
        10, 
        &value
    );

    MercuryCAN::Controller::Receiver rx;
    rx.addCyclicFrame(frame);

    std::thread injector([&]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));

        driver->injectRxFrame(
            identifier, 
            &receivedByte, 
            sizeof(receivedByte)
        );
    });

    if (!rx.awaitFrame(frame, 25)) {
        injector.join();
        std::cerr << "Cyclic frame was not received!" << std::endl;
        return 1;
    }

    injector.join();
    
    if (value != receivedByte || !frame.getUpdateFlag()) {
        std::cerr << "Cyclic awaited frame was not applied!" << std::endl;
        return 2;
    }

    return 0;
}