/**
 * \file    main.cpp (tc_09_TransmitSentNotification)
 * \brief   Tests the single-shot sent notification and its tick value.
 *
 * This testcase checks the sent signals of an single-shot message. Therefore
 * the count of emitted signals and the passed driver system time are checked. 
 * 
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/driver/mockDriver.hpp>
#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/model/runtime/frame.hpp>

#include <iostream>

static MercuryCAN::Driver::MockDriver* driver = nullptr;
static unsigned int sentCount          = 0;
static uint32_t sentTick               = 0;
static std::size_t traceSizeWhenSent   = 0;

int main(int argc, char** argv) {
    driver = static_cast<MercuryCAN::Driver::MockDriver*>(
        MercuryCAN::Driver::DriverInterface::getInstance()
    );

    MercuryCAN::Controller::Transmitter tx;

    constexpr uint16_t identifier = 0x456;
    volatile uint8_t value = 0xa5;
    
    MercuryCAN::Model::Runtime::Frame frame(
        identifier, 
        &value
    );
    
    SignalSlot::MetaObject::connect(
        &frame,
        &MercuryCAN::Model::Runtime::Frame::sent,
        +[](uint32_t tickCountMs) {
            sentCount++;
            sentTick = tickCountMs;
            traceSizeWhenSent = driver->txTrace.size();
        }
    );

    const uint32_t expectedTick = driver->getTickCountMs();
    tx.sendFrame(frame);

    if (1 != sentCount) {
        std::cerr << "Signal did not emit exactly once!" << std::endl;
        return 1;
    }

    if (expectedTick != sentTick) {
        std::cerr << "Sent signal carried wrong tick count!" << std::endl;
        return 2;
    }

    if (1 != traceSizeWhenSent || 1 != driver->txTrace.size()) {
        std::cerr << "Sent signal did not occur after recorded!" << std::endl;
        return 3;
    }

    const MercuryCAN::Driver::MockDriver::FrameEvent& event = driver->txTrace.front();

    if (identifier != event.identifier ||
        1 != event.payload.size()      ||
        event.payload.front() != value
    ) {
        std::cerr << "Transmission contained incorrect data!" << std::endl;
        return 4;
    }

    return 0;
}
