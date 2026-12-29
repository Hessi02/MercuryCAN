#include <MercuryCAN.hpp>

static volatile uint64_t maxPayloadType = 0x1028ac21072e9f31;

int main(int argc, char** argv) {
    MercuryCAN::Model::Runtime::Frame frame(
        0x001,
        &maxPayloadType
    );

    MercuryCAN::Controller::Transmitter tx;
    tx.sendFrame(frame);

    return 0;
}
