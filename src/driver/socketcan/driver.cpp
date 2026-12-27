#include "driver.hpp"

#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/controller/transmitter.hpp>

#include <cstring>
#include <iostream>
#include <chrono>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/can.h>
#include <linux/can/raw.h>

void MercuryCAN::Driver::SocketCanDriver::transmit(
    const uint16_t& identifier,
    const uint8_t* data,
    const std::size_t& payloadLength
) {
	if (0 > _socketHandle) {
		std::cerr << "Transmit error: No valid socket exists" << std::endl;
		return;
	}

	can_frame frameToSend {};

	frameToSend.can_id = identifier;
	frameToSend.can_dlc = payloadLength;

	for (uint8_t i = 0; i < payloadLength; i++)
		frameToSend.data[i] = data[i];

	ssize_t written = write(_socketHandle, &frameToSend, sizeof(frameToSend));

	if (sizeof(frameToSend) != written)
		std::cerr << "Transmit error: Frame was not sent completely" << std::endl;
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
    if (_txTimerThread.joinable())
        return;
        
    _txTimerThread = std::thread(
        [this](void) {
            using Clock = std::chrono::steady_clock;
            auto nextCycle = std::chrono::steady_clock::now();

            while (true) {
                DriverInterface* driver = MercuryCAN::Driver::DriverInterface::getInstance();
                
                emit driver->preTick(driver->getTickCountMs());

                nextCycle += std::chrono::milliseconds(1);
                std::this_thread::sleep_until(std::chrono::steady_clock::now());

                MercuryCAN::Controller::Transmitter::processTransmitCycle();

                const auto now =std::chrono::steady_clock::now();
            
                if (nextCycle < now)
                    nextCycle = now;

                emit driver->postTick(driver->getTickCountMs());
            }
        }
    );
}

MercuryCAN::Driver::SocketCanDriver::SocketCanDriver(void) {
	if (!createSocket())
		return;

	const std::string interfaceName = "vcan0";
	int interfaceIndex = -1;
	
	if(!lookupInterface(interfaceName, interfaceIndex))
	   return;	

	if(!bindSocket(_socketHandle, interfaceIndex))
	   return;

	std::cout << "Socket " << _socketHandle << " was bound to " 
			  << interfaceName << " (" << interfaceIndex << ")." << std::endl;	
}


bool MercuryCAN::Driver::SocketCanDriver::createSocket(void) {
	_socketHandle = socket(PF_CAN, SOCK_RAW, CAN_RAW);

	bool isValid = 0 <= _socketHandle;

	if (!isValid) 
		std::cerr << "Socket failed: " << std::strerror(errno) << std::endl;
	
	return isValid;
}

bool MercuryCAN::Driver::SocketCanDriver::lookupInterface(
		const std::string& interface, 
		int& index
) const {
 	ifreq request {};
	
	std::strncpy(
        request.ifr_name,
        interface.c_str(),
        IFNAMSIZ - 1
    );

	bool exists = 0 <= ioctl(_socketHandle, SIOCGIFINDEX, &request); 
	index = request.ifr_ifindex;

	if (exists)
		return true;
	
	std::cerr << "Interface lookup failed: " << std::strerror(errno) << std::endl;
	close(_socketHandle);

	return false;
}

bool MercuryCAN::Driver::SocketCanDriver::bindSocket(
	const int& socketHandle,
	const int& interfaceIndex
) const {
	sockaddr_can address {};
	address.can_family = AF_CAN;
  	address.can_ifindex = interfaceIndex;

	bool success = 0 <= bind(_socketHandle, reinterpret_cast<sockaddr*>(&address), sizeof(address));
	
	if (success)
		return true;

	std::cerr << "Binding socket failed: " << std::strerror(errno) << std::endl;
	close(_socketHandle);

	return false;
}
