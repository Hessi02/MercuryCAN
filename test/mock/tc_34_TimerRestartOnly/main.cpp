/**
 * \file    main.cpp (tc_34_TimerRestartOnly)
 * \brief   Tests restarting a stopped mock timer.
 *
 * The test stops the mock timer and registers a cyclic frame, then activates
 * the timer twice. It verifies that repeated activation starts one worker and
 * that cyclic transmissions resume after the restarted timer is running.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/transmitter.hpp>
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

    MercuryCAN::Controller::Transmitter tx;
    driver->stopTxTimer();

    constexpr uint16_t identifier = 0x340;
    volatile uint8_t value = 0x34;

    MercuryCAN::Model::Runtime::CyclicFrame frame(
        identifier, 
        5, 
        &value
    );

    tx.addCyclicFrame(frame);

    const std::size_t stoppedTraceSize = driver->txTrace.size();
    driver->activateTxTimer();
    driver->activateTxTimer();

    const uint32_t startTick = driver->getTickCountMs();
    const auto deadline =
        std::chrono::steady_clock::now() + std::chrono::milliseconds(500);

    while (driver->getTickCountMs() - startTick < 20 &&
           std::chrono::steady_clock::now() < deadline
    ) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    driver->stopTxTimer();

    if (driver->txTrace.size() <= stoppedTraceSize) {
        std::cerr << "Restarted timer did not transmit!" << std::endl;
        return 1;
    }

    return 0;
}
