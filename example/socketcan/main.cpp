#include <MercuryCAN.hpp>

static volatile double target = 0.0;
static volatile double output = 0.0;

static volatile unsigned char aliveCounter = 0;
static volatile unsigned char systemActive = 0;

int main(void) {
    MercuryCAN::Controller::Receiver rx;
    MercuryCAN::Controller::Transmitter tx;

    MercuryCAN::Model::Runtime::CyclicFrame inputFrame(
        0x01,
        1,
        &target
    );    

    MercuryCAN::Model::Runtime::CyclicFrame outputFrame(
        0x02,
        1,
        &output
    );

    MercuryCAN::Model::Runtime::CyclicFrame statusFrame(
        0x03,
        100,
        &systemActive,
        &aliveCounter
    );

    SignalSlot::MetaObject::connect(
        &statusFrame,
        &MercuryCAN::Model::Runtime::CyclicFrame::sent,
        +[](uint32_t) {
            systemActive = 1;
            aliveCounter += 1;               
        }
    );

    rx.addCyclicFrame(inputFrame);
    tx.addCyclicFrame(outputFrame);
    tx.addCyclicFrame(statusFrame);

    while (true);
}
