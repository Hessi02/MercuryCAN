#include <thread>
#include <chrono>
#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <cstdlib>

#include <MercuryCAN.hpp>

bool payloadMatches = false;
bool callbackExecuted = false;

static volatile uint64_t maxPayloadSegment = 0;

void onFrameReceivedCallback(uint32_t) {
    callbackExecuted = true;
}

int main(int argc, char** argv) {
    using namespace std::chrono;
    using namespace std::chrono_literals;

    auto start = steady_clock::now();

    pid_t processId = fork();

    if (-1 == processId)
        return 1;

    if (0 == processId) {
        std::this_thread::sleep_for(10ms);
        
        execlp(
            "cansend",
            "cansend",
            "vcan0",
            "001#00ff00ff00ff00ff",
            nullptr
        );
       
        _exit(127);    
    }
    
    MercuryCAN::Model::Runtime::Frame frame(
        0x001,
        &maxPayloadSegment
    );

    SignalSlot::MetaObject::connect(
        &frame,
        &MercuryCAN::Model::Runtime::Frame::received,
        &onFrameReceivedCallback
    );

    MercuryCAN::Controller::Receiver rx;
    rx.awaitFrame(frame);

    int status;
    
    waitpid(
        processId, 
        &status, 
        0
    );

    payloadMatches = 0x00ff00ff00ff00ff == maxPayloadSegment;
    return (payloadMatches && callbackExecuted ? 0 : 1);
}
