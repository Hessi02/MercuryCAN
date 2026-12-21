/**
 * \file    main.cpp (tc_20_NullTransmitPayload)
 * \brief   Tests that the mock driver rejects a null transmit payload.
 *
 * Direct transmission with a null data pointer must not create a trace entry.
 * The test uses a nonzero length to ensure that the mock driver rejects the
 * invalid payload before allocating or recording a frame event.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

 #include "../../../src/driver/mock/driver.hpp"

#include <iostream>

int main(int argc, char** argv) {
    MercuryCAN::Driver::MockDriver* driver =
        static_cast<MercuryCAN::Driver::MockDriver*>(
            MercuryCAN::Driver::DriverInterface::getInstance()
        );

    driver->stopTxTimer();

    const std::size_t initialTxCount = driver->txTrace.size();
    
    driver->transmit(
        0x200, 
        nullptr, 
        8
    );

    if (driver->txTrace.size() != initialTxCount) {
        std::cerr << "Null payload created a trace entry!" << std::endl;
        return 1;
    }

    return 0;
}
