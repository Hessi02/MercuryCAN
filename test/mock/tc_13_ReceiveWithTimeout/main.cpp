/**
 * \file    main.cpp (tc_13_ReceiveWithTimeout)
 * \brief   Tests successful Receiver::awaitFrame() reception.
 *
 * The test starts a receiver thread that injects a matching frame after 20 ms.
 * The awaitFrame() call must receive the frame before a 25 ms timeout and
 * update the frame payload and update flag.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>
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

    constexpr uint16_t identifier = 0x234;
    constexpr uint8_t receivedByte = 0x5a;
    volatile uint8_t byteToRecv = 0;

    MercuryCAN::Model::Runtime::CyclicFrame rxFrame(
        identifier, 
        10,
        &byteToRecv
    );

    MercuryCAN::Controller::Receiver rx;

    std::thread injector(
        [&]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            
            driver->injectRxFrame(
                identifier, 
                &receivedByte, 
                sizeof(receivedByte)
            );
        }
    );

    if (!rx.awaitFrame(rxFrame, 25)) {
        injector.join();
        std::cerr << "Frame was not received before timeout!" << std::endl;
        return 1;
    }

    injector.join();

    if (receivedByte != byteToRecv || !rxFrame.getUpdateFlag()) {
        std::cerr << "Received data or update flag is invalid!" << std::endl;
        return 2;
    }

    return 0;
}
