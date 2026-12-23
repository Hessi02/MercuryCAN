#include "driver.hpp"

#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/controller/transmitter.hpp>

void MercuryCAN::Driver::SocketCanDriver::transmit(
    const uint16_t& identifier,
    const uint8_t* data,
    const std::size_t& payloadLength
) {

}

void MercuryCAN::Driver::SocketCanDriver::addRxFrame(
    const uint16_t& identifier, 
    const uint8_t& length
) {

}

void MercuryCAN::Driver::SocketCanDriver::removeRxFrame(
    const uint16_t& identifier
) {

}

void MercuryCAN::Driver::SocketCanDriver::activateTxTimer(void) {
}

MercuryCAN::Driver::SocketCanDriver::SocketCanDriver(void) {
}
