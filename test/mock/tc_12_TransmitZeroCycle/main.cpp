/**
 * \file    main.cpp (tc_12_TransmitZeroCycle)
 * \brief   Tests that a cyclic message with a zero interval is not sent.
 *
 * The transmitter is advanced through several cycles and must neither send the
 * message nor emit its pre-send or sent notifications.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <iostream>

static unsigned int preSendCount = 0;
static unsigned int sentCount = 0;

void connectNotifications(MercuryCAN::Model::Runtime::CyclicFrame& frame) {
    SignalSlot::MetaObject::connect(
        &frame, 
        &MercuryCAN::Model::Runtime::Frame::preSend,
        +[](uint32_t) { 
            preSendCount++; 
        }
    );

    SignalSlot::MetaObject::connect(
        &frame, 
        &MercuryCAN::Model::Runtime::Frame::sent,
        +[](uint32_t) { 
            sentCount++; 
        }
    );
}

bool verifyNoTransmission(
    const MercuryCAN::Driver::MockDriver &driver,
    const std::size_t initialTxCount
) {
    if (initialTxCount != driver.txTrace.size()) {
        std::cerr << "Zero-interval message was transmitted!" << std::endl;
        return false;
    }

    if (0 != preSendCount || 0 != sentCount) {
        std::cerr << "Zero-interval message emitted signals!" << std::endl;
        return false;
    }

    return true;
}

void processThreeCycles(void) {
    for (unsigned int i = 0; i < 3; i++)
        MercuryCAN::Controller::Transmitter::processTransmitCycle();
}

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    MercuryCAN::Controller::Transmitter transmitter;
    driver->stopTxTimer();

    constexpr uint16_t identifier = 0x402;
    volatile uint8_t byteToTransmit = 0x5a;

    MercuryCAN::Model::Runtime::CyclicFrame frame(
        identifier, 
        0,
        &byteToTransmit
    );

    connectNotifications(frame);

    transmitter.addCyclicFrame(frame);

    const std::size_t initialTxCount = driver->txTrace.size();

    processThreeCycles();

    if (!verifyNoTransmission(*driver, initialTxCount))
        return 1;

    return 0;
}
