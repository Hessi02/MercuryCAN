#include "system.hpp"

#include <MercuryCAN/model/runtime/cyclicFrame.hpp>
#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/support/metaObject.hpp>
#include <MercuryCAN/driver/driverInterface.hpp>

int main(void) {
    System ltiSystem;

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

    MercuryCAN::Controller::Receiver receiver;
    receiver.addCyclicFrame(inputFrame);

    MercuryCAN::Driver::DriverInterface* driver = MercuryCAN::Driver::DriverInterface::getInstance();
    
    SignalSlot::MetaObject::connect(
        driver,
        &MercuryCAN::Driver::DriverInterface::postTick,
        &ltiSystem,
        &System::process
    ); 

    MercuryCAN::Controller::Transmitter transmitter;
    transmitter.addCyclicFrame(outputFrame);

    driver->enterIdleSleep();
}