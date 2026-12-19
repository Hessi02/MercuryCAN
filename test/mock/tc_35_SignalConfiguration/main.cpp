/**
 * \file    main.cpp (tc_35_SignalConfiguration)
 * \brief   Tests the Runtime::Signal configuration interface.
 *
 * The test initializes a volatile 16-bit signal data object and creates a
 * Runtime::Signal configuration for it. It verifies that the configuration
 * reports the correct data size and retains the exact supplied data pointer.
 * No transmitter or driver operation is required for this focused test case.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/model/runtime/signal.hpp>

#include <cstdint>
#include <iostream>

int main(int argc, char** argv) {
    volatile uint16_t runtimeSignalData = 0;

    MercuryCAN::Model::Runtime::Signal<volatile uint16_t> signalConfiguration(
        &runtimeSignalData
    );

    if (signalConfiguration.getDataSize() != sizeof(uint16_t) ||
        signalConfiguration.getDataPtr() != &runtimeSignalData
    ) {
        std::cerr << "Configuration returned incorrect data!" << std::endl;
        return 1;
    }

    return 0;
}
