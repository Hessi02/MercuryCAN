/**
 * \file    main.cpp (tc_18_TimerTickNotifications)
 * \brief   Tests driver preTick and postTick notification order.
 *
 * The test manually invokes the transmitter cycle between preTick and postTick
 * notifications. It verifies that preTick receives the old tick value and
 * postTick observes the incremented tick count exactly once.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/model/runtime/frame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <iostream>

static std::size_t preTickCount = 0;
static std::size_t postTickCount = 0;

static uint32_t preTickValue = 0;
static uint32_t postTickValue = 0;

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    MercuryCAN::Controller::Transmitter tx;
    driver->stopTxTimer();

    SignalSlot::MetaObject::connect(
        driver, 
        &MercuryCAN::Driver::DriverInterface::preTick,
        +[](uint32_t tickCount) {
            preTickCount++;
            preTickValue = tickCount;
        }
    );

    SignalSlot::MetaObject::connect(
        driver, 
        &MercuryCAN::Driver::DriverInterface::postTick,
        +[](uint32_t tickCount) {
            postTickCount++;
            postTickValue = tickCount;
        }
    );

    const uint32_t initialTick = driver->getTickCountMs();
    emit driver->preTick(initialTick);
    MercuryCAN::Controller::Transmitter::processTransmitCycle();
    emit driver->postTick(initialTick + 1);

    if (preTickCount != 1 || postTickCount != 1) {
        std::cerr << "Timer tick signals were not emitted once!" << std::endl;
        return 1;
    }

    if (preTickCount != 1) {
        std::cerr << "Pre-tick notification count is invalid!" << std::endl;
        return 2;
    }

    if (preTickValue != initialTick) {
        std::cerr << "preTick saw the incremented tick count!" << std::endl;
        return 3;
    }

    if (postTickValue != initialTick + 1 ||
        driver->getTickCountMs() != initialTick + 1
    ) {
        std::cerr << "postTick did not observe the increment!" << std::endl;
        return 4;
    }

    return 0;
}
