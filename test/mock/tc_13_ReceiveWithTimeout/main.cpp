/**
 * \file    main.cpp (tc_13_ReceiveWithTimeout)
 * \brief   Tests successful and expired Receiver::awaitFrame() timeouts.
 * 
 * This testcase checks whether the timeout functionality of the awaitFrame()
 * method of the Receiver class works properly. Therfore a message is awaited 
 * and then received before the timeout is expired. In the next step a message
 * is awaited but not injected via mock class. This shall expect in the intended 
 * behavior - otherwise output to stderr and return value unequal to zero.
 * 
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/driver/mockDriver.hpp>
#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/model/runtime/frame.hpp>

#include <chrono>
#include <iostream>
#include <thread>

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver = static_cast<MercuryCAN::Driver::MockDriver*>(
        MercuryCAN::Driver::DriverInterface::getInstance()
    );

    constexpr uint16_t identifier  = 0x234;
    constexpr uint8_t receivedByte = 0x5a;
    volatile uint8_t byteToRecv    = 0;

    MercuryCAN::Model::Runtime::Frame rxFrame(
        identifier, 
        &byteToRecv
    );

    MercuryCAN::Controller::Receiver rx;

    std::thread injector([&]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));

        driver->injectRxFrame(
            identifier, 
            &receivedByte, 
            sizeof(receivedByte)
        );
    });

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

    constexpr uint32_t timeoutMs = 30;
    const auto start = std::chrono::steady_clock::now();

    if (rx.awaitFrame(rxFrame, timeoutMs)) {
        std::cerr << "awaitFrame() succeeded without receiving!" << std::endl;
        return 3;
    }

    const auto elapsed = std::chrono::steady_clock::now() - start;

    if (elapsed < std::chrono::milliseconds(timeoutMs)) {
        std::cerr << "awaitFrame() returned before timeout!" << std::endl;
        return 4;
    }

    if (rxFrame.getUpdateFlag()) {
        std::cerr << "Timed-out wait left update flag set!" << std::endl;
        return 5;
    }

    return 0;
}
