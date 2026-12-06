#include "system.hpp"

#include <MercuryCAN.hpp>

static volatile unsigned char aliveCounter = 0;
static volatile unsigned char systemActive = 0;

int main(void) {
    System ltiSystem;

    MercuryCAN::Controller::Receiver rx;
    MercuryCAN::Controller::Transmitter tx;

    MercuryCAN::Model::Runtime::CyclicFrame inputFrame(
        0x01,
        1,
        &ltiSystem.input
    );    

    MercuryCAN::Model::Runtime::CyclicFrame outputFrame(
        0x02,
        1,
        &ltiSystem.output
    );

    MercuryCAN::Model::Runtime::CyclicFrame statusFrame(
        0x03,
        100,
        &systemActive,
        &aliveCounter
    );

    MercuryCAN::Driver::DriverInterface* driver = 
        MercuryCAN::Driver::DriverInterface::getInstance();
    
    SignalSlot::MetaObject::connect(
        driver,
        &MercuryCAN::Driver::DriverInterface::postTick,
        &ltiSystem,
        &System::process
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

    driver->enterIdleSleep();
}