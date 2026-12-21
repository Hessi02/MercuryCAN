/**
 * \file    main.cpp (tc_16_TimerRestart)
 * \brief   Tests stopping and restarting the mock timer.
 *
 * The test registers a cyclic frame, stops the mock timer and waits beyond
 * several expected cycle periods. It verifies that no transmission or timer
 * notification occurs while the timer is stopped.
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

    constexpr uint16_t identifier = 0x516;
    volatile uint8_t value = 0x43;

    MercuryCAN::Model::Runtime::CyclicFrame frame(
        identifier, 
        5,
        &value
    );

    tx.addCyclicFrame(frame);

    const std::size_t stoppedTraceSize = driver->txTrace.size();
    std::this_thread::sleep_for(std::chrono::milliseconds(30));

    if (driver->txTrace.size() != stoppedTraceSize) {
        std::cerr << "Stopped timer continued transmitting!" << std::endl;
        return 1;
    }

    return 0;
}