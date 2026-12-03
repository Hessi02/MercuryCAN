#include <MercuryCAN/driver/socketCanDriver.hpp>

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

__attribute__((noreturn))
void MercuryCAN::Driver::SocketCanDriver::enterIdleSleep(void) const {

}

void MercuryCAN::Driver::SocketCanDriver::removeRxFrame(
    const uint16_t& identifier
) {

}

MercuryCAN::Driver::SocketCanDriver::SocketCanDriver(void) {

}
