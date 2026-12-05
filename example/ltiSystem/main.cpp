#include "system.hpp"

#include <MercuryCAN/model/runtime/cyclicFrame.hpp>
#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/support/metaObject.hpp>
#include <MercuryCAN/driver/driverInterface.hpp>

static volatile unsigned char systemState = 0;
static volatile unsigned char rollingCounter = 0;
    
int main(void) {
    System ltiSystem;

    MercuryCAN::Model::Runtime::CyclicFrame inputFrame(
        0x01,
        1,
        &ltiSystem.input
    );    

    MercuryCAN::Controller::Receiver rx;
    rx.addCyclicFrame(inputFrame);

    MercuryCAN::Driver::DriverInterface* driver = 
        MercuryCAN::Driver::DriverInterface::getInstance();
    
    SignalSlot::MetaObject::connect(
        driver,
        &MercuryCAN::Driver::DriverInterface::postTick,
        &ltiSystem,
        &System::process
    ); 

    MercuryCAN::Model::Runtime::CyclicFrame outputFrame(
        0x02,
        1,
        &ltiSystem.output
    );

    MercuryCAN::Model::Runtime::CyclicFrame statusFrame(
        0x03,
        1,
        &systemState,
        &rollingCounter
    );

    SignalSlot::MetaObject::connect(
        &statusFrame,
        &MercuryCAN::Model::Runtime::CyclicFrame::sent,
        +[](uint32_t) {
            rollingCounter += 1;               
        }
    );

    MercuryCAN::Controller::Transmitter tx;
    tx.addCyclicFrame(outputFrame);
    tx.addCyclicFrame(statusFrame);

    systemState = 4;

    driver->enterIdleSleep();
}