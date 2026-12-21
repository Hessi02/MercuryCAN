/**
 * \file    main.cpp (tc_29_CyclicNotificationTraceOrder)
 * \brief   Tests cyclic notification timing relative to the TX trace.
 *
 * The test connects callbacks to preSend and sent and records the TX trace size
 * from each callback. It verifies that preSend runs before the trace grows and
 * that sent observes the completed transmission entry.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <iostream>

static MercuryCAN::Driver::MockDriver* driver = nullptr;
static std::size_t traceSizeAtPreSend = 0;
static std::size_t traceSizeAtSent = 0;

int main(int argc, char** argv) {
    driver = static_cast<MercuryCAN::Driver::MockDriver*>(
        MercuryCAN::Driver::DriverInterface::getInstance()
    );

    MercuryCAN::Controller::Transmitter tx;
    driver->stopTxTimer();

    constexpr uint16_t identifier = 0x290;
    volatile uint8_t value = 0x29;

    MercuryCAN::Model::Runtime::CyclicFrame frame(
        identifier, 
        1, 
        &value
    );

    SignalSlot::MetaObject::connect(
        &frame, 
        &MercuryCAN::Model::Runtime::Frame::preSend,
        +[](uint32_t) { 
            traceSizeAtPreSend = driver->txTrace.size(); 
        }
    );

    SignalSlot::MetaObject::connect(
        &frame, 
        &MercuryCAN::Model::Runtime::Frame::sent,
        +[](uint32_t) { 
            traceSizeAtSent = driver->txTrace.size(); 
        }
    );

    tx.addCyclicFrame(frame);

    const std::size_t initialTxCount = driver->txTrace.size();
    MercuryCAN::Controller::Transmitter::processTransmitCycle();

    if (traceSizeAtPreSend != initialTxCount) {
        std::cerr << "Saw transmission that had not occurred yet!" << std::endl;
        return 1;
    }

    if (traceSizeAtSent != initialTxCount + 1) {
        std::cerr << "sent did not see the completed trace entry!" << std::endl;
        return 2;
    }

    return 0;
}
