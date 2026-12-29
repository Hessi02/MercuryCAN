/**
 * \file    main.cpp (tc_35_PayloadSegmentConfiguration)
 * \brief   Tests the Runtime::PayloadSegment configuration interface.
 *
 * The test initializes a volatile 16-bit payload data object and creates a
 * Runtime::PayloadSegment configuration for it. It verifies that the
 * configuration reports the correct data size and retains the exact supplied
 * data pointer.
 * No transmitter or driver operation is required for this focused test case.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/model/runtime/payloadSegment.hpp>

#include <cstdint>
#include <iostream>

int main(int argc, char** argv) {
    volatile uint16_t runtimePayloadData = 0;

    MercuryCAN::Model::Runtime::PayloadSegment<volatile uint16_t>
        payloadSegmentConfiguration(
        &runtimePayloadData
    );

    if (payloadSegmentConfiguration.getDataSize() != sizeof(uint16_t) ||
        payloadSegmentConfiguration.getDataPtr() != &runtimePayloadData
    ) {
        std::cerr << "Configuration returned incorrect data!" << std::endl;
        return 1;
    }

    return 0;
}
