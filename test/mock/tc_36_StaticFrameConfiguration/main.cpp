/**
 * \file    main.cpp (tc_36_StaticFrameConfiguration)
 * \brief   Tests static Frame and CyclicFrame configuration properties.
 *
 * The test evaluates compile-time Frame and CyclicFrame configurations for
 * single-signal and empty-payload cases. It verifies identifiers, cycle times
 * and payload sizes without creating a mock driver or transmitting a frame.
 *
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <MercuryCAN/model/runtime/cyclicFrame.hpp>
#include <MercuryCAN/model/runtime/frame.hpp>

static_assert(
    []{
        int signal = 0;        
        
        MercuryCAN::Model::Runtime::Frame frame(
            0x123, 
            &signal
        );
        
        return frame.getIdentifier() == 0x123 &&
               frame.getPayloadSize() == sizeof(signal);
    }()
);

static_assert(
    []{
        MercuryCAN::Model::Runtime::Frame frame(0x124);
        
        return frame.getIdentifier() == 0x124 && 
               frame.getPayloadSize() == 0;
    }()
);

static_assert(
    []{
        int signal = 0;
        
        MercuryCAN::Model::Runtime::CyclicFrame frame(
            0x125, 
            10, 
            &signal
        );
    
        return frame.getIdentifier() == 0x125 && 
               frame.getCycleTime() == 10 &&
               frame.getPayloadSize() == sizeof(signal);
    }()
);

static_assert(
    []{
        MercuryCAN::Model::Runtime::CyclicFrame frame(
            0x126, 
            20
        );
    
        return frame.getIdentifier() == 0x126 && 
               frame.getCycleTime() == 20 &&
               frame.getPayloadSize() == 0;
    }()
);

int main(int argc, char** argv) { return 0; }
