#include <avr/io.h>

#include <MercuryCAN/model/interaction/interactionLayer.hpp>

using MercuryCAN::Model::Configuration;
using MercuryCAN::Model::Interaction;

int main(void) {
    DDRA = 0xff;

    constexpr Database dbc(DBC);
    InteractionLayer::configureFrom(dbc, "RelayBox");
   
    auto updateOutputs = 
        +[](uint32_t) {
            PORTA = InteractionLayer::getSignal<uint8_t>("Control.PORTA");
        }

    InteractionLayer::addOnMessageReceivedCallback(
        "RelayControl",
        updateOutputs        
    );

    InteractionLayer::activate();
    InteractionLayer::setSignal<uint8_t>("Information.InternalSystemState", 1);
    
    while (true);
}