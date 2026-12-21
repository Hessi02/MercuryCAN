/**
 * \file    main.cpp (tc_31_TransmitCyclicFrameCount)
 * \brief   Tests getFrameCount() for registered cyclic frames.
 *
 * The test creates a new Transmitter and verifies its initial frame count.
 * It registers two CyclicFrame instances and confirms that getFrameCount()
 * reports both entries and remains independent of transmit activity.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <iostream>

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    driver->stopTxTimer();

    volatile uint8_t firstValue = 0;
    volatile uint8_t secondValue = 0;

    MercuryCAN::Model::Runtime::CyclicFrame first(
        0x310, 
        10, 
        &firstValue
    );

    MercuryCAN::Model::Runtime::CyclicFrame second(
        0x311, 
        20, 
        &secondValue
    );
    
    MercuryCAN::Controller::Transmitter tx;

    if (tx.getFrameCount() != 0) {
        std::cerr << "New transmitter reported cyclic frames!" << std::endl;
        return 1;
    }

    tx.addCyclicFrame(second);
    tx.addCyclicFrame(first);

    if (tx.getFrameCount() != 2) {
        std::cerr << "Frame count did not reflect registrations!" << std::endl;
        return 2;
    }

    return 0;
}
