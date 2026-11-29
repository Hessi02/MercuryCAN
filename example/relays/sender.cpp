#include <avr/io.h>

#include <MercuryCAN/model/interaction/interactionLayer.hpp>

using MercuryCAN::Model::Configuration;
using MercuryCAN::Model::Interaction;

int main(void) {
    DDRA = 0x00;
    
    constexpr Database dbc(DBC);
    InteractionLayer::configureFrom(dbc, "Sender");

    auto readInputs = 
        +[](uint32_t) {
            InteractionLayer::setSignal<uint8_t>("Control.PORTA", PINA);
        }

    InteractionLayer::addOnMessagePreSendCallback(
        "RelayControl",
        readInputs 
    );

    InteractionLayer::activate();

    while (true);
}