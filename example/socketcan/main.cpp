#include <MercuryCAN.hpp>

static volatile uint32_t value = 1;

int main(void) {
    MercuryCAN::Controller::Receiver rx;
    MercuryCAN::Controller::Transmitter tx;

    MercuryCAN::Model::Runtime::CyclicFrame inputFrame(
        0x01,
        100,
        &value
    );    

    MercuryCAN::Model::Runtime::CyclicFrame outputFrame(
        0x02,
        100,
        &value
    );

    rx.addCyclicFrame(inputFrame);
    tx.addCyclicFrame(outputFrame);

    while (true);
}
