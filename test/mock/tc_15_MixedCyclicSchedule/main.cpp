/**
 * \file    main.cpp (tc_15_MixedCyclicSchedule)
 * \brief   Tests simultaneous cyclic and zero-cycle frame registration.
 *
 * The test advances several cycles with one due frame and one frame whose cycle 
 * time is zero. It verifies that the scheduler transmits and notifies only the 
 * due frame while the disabled frame remains unchanged.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <iostream>

static std::size_t duePreSendCount = 0;
static std::size_t dueSentCount = 0;
static std::size_t disabledPreSendCount = 0;
static std::size_t disabledSentCount = 0;

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    MercuryCAN::Controller::Transmitter tx;
    driver->stopTxTimer();

    constexpr uint16_t dueIdentifier = 0x515;
    constexpr uint16_t disabledIdentifier = 0x516;
    volatile uint8_t dueValue = 0x41;
    volatile uint8_t disabledValue = 0x42;

    MercuryCAN::Model::Runtime::CyclicFrame dueFrame(
        dueIdentifier, 
        2,
        &dueValue
    );

    MercuryCAN::Model::Runtime::CyclicFrame disabledFrame(
        disabledIdentifier, 
        0,
        &disabledValue
    );

    SignalSlot::MetaObject::connect(
        &dueFrame, 
        &MercuryCAN::Model::Runtime::Frame::preSend,
        +[](uint32_t) { 
            duePreSendCount++; 
        }
    );

    SignalSlot::MetaObject::connect(
        &dueFrame, 
        &MercuryCAN::Model::Runtime::Frame::sent,
        +[](uint32_t) { 
            dueSentCount++; 
        }
    );

    SignalSlot::MetaObject::connect(
        &disabledFrame, 
        &MercuryCAN::Model::Runtime::Frame::preSend,
        +[](uint32_t) { 
            disabledPreSendCount++; 
        }
    );

    SignalSlot::MetaObject::connect(
        &disabledFrame, 
        &MercuryCAN::Model::Runtime::Frame::sent,
        +[](uint32_t) { 
            disabledSentCount++; 
        }
    );

    tx.addCyclicFrame(disabledFrame);
    tx.addCyclicFrame(dueFrame);

    if (tx.getFrameCount() != 2) {
        std::cerr << "Mixed schedule did not register both frames!" << std::endl;
        return 1;
    }

    const std::size_t initialTxCount = driver->txTrace.size();
    
    for (std::size_t i = 0; i < 6; i++)
        MercuryCAN::Controller::Transmitter::processTransmitCycle();

    if (initialTxCount + 3 != driver->txTrace.size()) {
        std::cerr << "Mixed schedule transmitted an invalid count!" << std::endl;
        return 2;
    }

    if (3 != duePreSendCount || 
        3 != dueSentCount ||
        0 != disabledPreSendCount || 
        0 != disabledSentCount
    ) {
        std::cerr << "Mixed schedule emitted signals incorrectly!" << std::endl;
        return 3;
    }

    for (std::size_t i = initialTxCount; i < driver->txTrace.size(); i++) {
        const MercuryCAN::Driver::MockDriver::FrameEvent& event =
            driver->txTrace[i];

        if (event.identifier != dueIdentifier || 
            event.payload.size() != 1 ||
            event.payload.front() != dueValue
        ) {
            std::cerr << "Mixed schedule transmitted an unexpected frame!" << std::endl;
            return 4;
        }
    }

    return 0;
}
