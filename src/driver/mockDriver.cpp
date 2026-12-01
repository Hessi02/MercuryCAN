/**
 * \file    mockDriver.cpp
 * \brief   Implements the test double for the CAN driver interface.
 *
 * MockDriver records transmitted and received frames, forwards injected receive 
 * frames to the registered Receiver, and provides a background millisecond 
 * timer for cyclic transmission processing. It simulates driver behavior 
 * without CAN hardware, allowing controller and message behavior to be 
 * exercised in tests. The timer thread is stopped and joined when the driver is 
 * destroyed.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/driver/mockDriver.hpp>
#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/controller/transmitter.hpp>

void MercuryCAN::Driver::MockDriver::transmit(
    const uint16_t& identifier,
    const uint8_t* data,
    const std::size_t& payloadLength
) {
    if (!data) 
        return;

    FrameEvent event;
    event.identifier = identifier;
    event.payload.assign(data, data + payloadLength);
    event.timestamp = std::chrono::high_resolution_clock::now();
    txTrace.push_back(event);
}

void MercuryCAN::Driver::MockDriver::forwardReceiveFrame(
    const uint16_t& identifier,
    const uint8_t* data,
    const std::size_t& payloadLength
) {
    if (_receiver)
        _receiver->processRxData(identifier, data, payloadLength);

    FrameEvent event;
    event.identifier = identifier;
    event.payload.assign(data, data + payloadLength);
    event.timestamp = std::chrono::high_resolution_clock::now();
    rxTrace.push_back(event);
}

void MercuryCAN::Driver::MockDriver::addRxFrame(
    const uint16_t& identifier, const uint8_t& length
) {

}

__attribute__((noreturn))
void MercuryCAN::Driver::MockDriver::enterIdleSleep(void) const {
    while (true); 
}

void MercuryCAN::Driver::MockDriver::removeRxFrame(
    const uint16_t& identifier
) {

}

void MercuryCAN::Driver::MockDriver::activateTxTimer(void) {
    std::lock_guard<std::mutex> lock(_txTimerMutex);

    if (_txTimerThread.joinable())
        return;

    _txTimerRunning.store(true);
    try {
        _txTimerThread = std::thread([this]() {
            using Clock = std::chrono::steady_clock;
            constexpr auto cyclePeriod = std::chrono::milliseconds(1);
            auto nextCycle = Clock::now();

            while (_txTimerRunning.load()) {
                DriverInterface* driver = MercuryCAN::Driver::DriverInterface::getInstance();
                emit driver->preTick(driver->getTickCountMs());

                nextCycle += cyclePeriod;
                std::this_thread::sleep_until(nextCycle);

                if (!_txTimerRunning.load())
                    break;

                MercuryCAN::Controller::Transmitter::processTransmitCycle();

                const auto now = Clock::now();
                if (nextCycle < now)
                    nextCycle = now;

                emit driver->postTick(driver->getTickCountMs());
            }
        });
    } catch (...) {
        _txTimerRunning.store(false);
        throw;
    }
}

void MercuryCAN::Driver::MockDriver::stopTxTimer(void) {
    std::lock_guard<std::mutex> lock(_txTimerMutex);
    _txTimerRunning.store(false);

    if (_txTimerThread.joinable())
        _txTimerThread.join();
}

MercuryCAN::Driver::MockDriver::~MockDriver() {
    stopTxTimer();
}

void MercuryCAN::Driver::MockDriver::setReceiverInstance(
    MercuryCAN::Controller::Receiver* recv
) {
    _receiver = recv;
}

uint32_t MercuryCAN::Driver::MockDriver::getTickCountMs(void) const {
    return _tickCountMs.load();
}

void MercuryCAN::Driver::MockDriver::incrementTickCountMs(void) {
    _tickCountMs.fetch_add(1);
}

void MercuryCAN::Driver::MockDriver::injectRxFrame(
    const uint16_t& identifier,
    const uint8_t* data,
    const std::size_t& payloadLength
) {
    forwardReceiveFrame(identifier, data, payloadLength);
}