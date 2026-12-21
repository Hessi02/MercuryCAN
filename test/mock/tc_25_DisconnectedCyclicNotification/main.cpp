/**
 * \file    main.cpp (tc_25_DisconnectedCyclicNotification)
 * \brief   Tests disconnecting a cyclic sent notification.
 *
 * The test connects preSend and sent callbacks to a cyclic frame and 
 * disconnects only sent. It advances multiple cycles and verifies that preSend
 * remains active while the selected sent callback is no longer invoked.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

#include "../../../src/driver/mock/driver.hpp"

#include <iostream>

static std::size_t preSendCount = 0;
static std::size_t sentCount = 0;

static void preSendCallback(uint32_t) { 
    preSendCount++; 
}

static void sentCallback(uint32_t) { 
    sentCount++; 
}

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    MercuryCAN::Controller::Transmitter tx;
    driver->stopTxTimer();

    constexpr uint16_t identifier = 0x250;
    volatile uint8_t value = 0x25;

    MercuryCAN::Model::Runtime::CyclicFrame frame(
        identifier, 
        2, 
        &value
    );

    SignalSlot::MetaObject::connect(
        &frame, 
        &MercuryCAN::Model::Runtime::Frame::preSend, 
        preSendCallback
    );

    SignalSlot::MetaObject::connect(
        &frame, 
        &MercuryCAN::Model::Runtime::Frame::sent, 
        sentCallback
    );

    tx.addCyclicFrame(frame);

    SignalSlot::MetaObject::disconnect(
        &frame, 
        &MercuryCAN::Model::Runtime::Frame::sent, 
        sentCallback
    );

    const std::size_t initialTxCount = driver->txTrace.size();

    for (std::size_t i = 0; i < 4; i++)
        MercuryCAN::Controller::Transmitter::processTransmitCycle();

    if (initialTxCount + 2 != driver->txTrace.size()) {
        std::cerr << "Recorded wrong transmissions!" << std::endl;
        return 1;
    }

    if (preSendCount != 2) {
        std::cerr << "PreSend callback did not remain connected!" << std::endl;
        return 2;
    }

    if (sentCount != 0) {
        std::cerr << "Disconnected callback was still invoked!" << std::endl;
        return 3;
    }

    return 0;
}
