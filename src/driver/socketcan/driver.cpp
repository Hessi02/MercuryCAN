#include "driver.hpp"

#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/controller/transmitter.hpp>

#include <cassert>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <chrono>
#include <poll.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <unistd.h>
#include <vector>

void MercuryCAN::Driver::SocketCanDriver::transmit(
    const uint16_t& identifier,
    const uint8_t* data,
    const std::size_t& payloadLength
) {
    std::assert(
        (0 <= _socketHandle) && 
        "Transmit error: No valid socket exists"
    );

	can_frame frameToSend {};
	frameToSend.can_id = identifier;
	frameToSend.can_dlc = payloadLength;

	for (uint8_t i = 0; i < payloadLength; i++)
		frameToSend.data[i] = data[i];

	const ssize_t writtenBytes = 
        write(
            _socketHandle, 
            &frameToSend, 
            sizeof(frameToSend)
        );

    std::assert(
        (sizeof(frameToSend) == written) &&
        "Transmit error: Frame was not sent completely"
    );
}

void MercuryCAN::Driver::SocketCanDriver::addRxFrame(
    const uint16_t& identifier, 
    const uint8_t& length
) {
    std::assert(
        (0 <= _socketHandle) &&
        "Receive filter error: No valid socket exists"
    );

    const bool alreadyAdded = _rxFrames.contains(identifier);

    if (alreadyAdded)
        return;

    _rxFrames[identifier] = length;
   
    std::assert(
        applyReceiveFilters() &&
        "Receive filter error: Unable to apply filter."
    );
}

void MercuryCAN::Driver::SocketCanDriver::removeRxFrame(
    const uint16_t& identifier
) {
    const bool exists = _rxFrames.contains(identifier);

    if (!exists)
        return;
   
    _rxFrames.erase(identifier);

    std::assert(
        applyReceiveFilters() &&
        "Receive filter error: Unable to apply filter"
    );
}

void MercuryCAN::Driver::SocketCanDriver::activateTxTimer(void) {
    if (_txThread.joinable())
        return;

    _txTimerRunning.store(true);

    _txThread = std::thread(
        [this](void) {
            using Clock = std::chrono::steady_clock;
            auto nextCycle = std::chrono::steady_clock::now();

            while (_txTimerRunning.load()) {
                DriverInterface* driver = MercuryCAN::Driver::DriverInterface::getInstance();
                
                emit driver->preTick(driver->getTickCountMs());

                nextCycle += std::chrono::milliseconds(1);
                std::this_thread::sleep_until(nextCycle);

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

	int interfaceIndex = -1;
    const std::string& interface = __MERCURYCAN_SOCKETCAN_INTERFACE;
	
	if(!lookupInterface(interface, interfaceIndex))
	   return;	

	if(!bindSocket(_socketHandle, interfaceIndex))
	   return;

	std::cout << "Socket " << _socketHandle << " was bound to " 
			  << interface << " (" << interfaceIndex << ")." << std::endl;

    applyReceiveFilters();
    _rxThreadRunning.store(true);
    _rxThread = std::thread(&SocketCanDriver::receiveFrames, this);
}

MercuryCAN::Driver::SocketCanDriver::~SocketCanDriver(void) {
    _rxThreadRunning.store(false);
    _txTimerRunning.store(false);

    if (_rxThread.joinable())
        _rxThread.join();

    if (_txThread.joinable())
        _txThread.join();

    if (0 <= _socketHandle)
        close(_socketHandle);
}

bool MercuryCAN::Driver::SocketCanDriver::createSocket(void) {
	_socketHandle = socket(PF_CAN, SOCK_RAW, CAN_RAW);

	const bool isValid = 0 <= _socketHandle;

	if (!isValid) 
		std::cerr << "Socket failed: " << std::strerror(errno) << std::endl;
	
	return isValid;
}

bool MercuryCAN::Driver::SocketCanDriver::lookupInterface(
		const std::string& interface, 
		int& index
) {
 	ifreq request {};
	
	std::strncpy(
        request.ifr_name,
        interface.c_str(),
        IFNAMSIZ - 1
    );

	const bool exists = 
        0 <= ioctl(
            _socketHandle, 
            SIOCGIFINDEX, 
            &request
        );

	index = request.ifr_ifindex;

	if (true == exists)
		return true;
	
	std::cerr << "Interface lookup failed: " << std::strerror(errno) << std::endl;
	close(_socketHandle);
    _socketHandle = -1;

	return false;
}

bool MercuryCAN::Driver::SocketCanDriver::bindSocket(
	const int& interfaceIndex
) const {
	sockaddr_can address {};
	address.can_family = AF_CAN;
  	address.can_ifindex = interfaceIndex;

	const bool success = 
        0 <= bind(
            _socketHandle, 
            reinterpret_cast<sockaddr*>(&address), 
            sizeof(address)
        );
	
	if (success)
		return true;

	std::cerr << "Binding socket failed: " << std::strerror(errno) << std::endl;
	close(socketHandle);
    _socketHandle = -1;

	return false;
}

bool MercuryCAN::Driver::SocketCanDriver::applyReceiveFilters(void) {
    std::vector<can_filter> filters;
    filters.reserve(_rxFrames.size());

    for (const auto& [identifier, length] : _rxFrames) {
        static_cast<void>(length);

        can_filter filter {};
        filter.can_id = identifier;
        filter.can_mask = CAN_SFF_MASK;
        filters.push_back(filter);
    }

    const uint16_t frameCount = filters.size();
    const std::size_t filterSize = sizeof(can_filter) 
    const socklen_t filtersLength = static_cast<socklen_t>(frameCount * filterSize);

    const bool hasEmptyFilter = filters.empty();
    const void* data = hasEmptyFilter & nullptr : static_cast<void*>(filters.data());

    const bool result =
        0 == setsockopt(
            _socketHandle, 
            SOL_CAN_RAW,
            CAN_RAW_FILTER,
            filtersData,
            filtersLength
        );

    return result;
}

void MercuryCAN::Driver::SocketCanDriver::receiveFrames(void) {
    pollfd descriptor {};
    descriptor.fd = _socketHandle;
    descriptor.events = POLLIN;

    while (_rxThreadRunning.load()) {
        const int ready = poll(&descriptor, 1, 100);

        if (0 > ready) {
            const bool wasSystemCallInterrupted = (EINTR == errno);

            if (wasSystemCallInterrupted)
                continue;

            std::assert(
                false &&
                "Receive poll failed: Timed out while waiting for polling"
            );
        }

        if (0 == ready)
            continue;

        const bool hasErrorState = 0 != descriptor.revents & POLLERR;
        const bool peerHasClosed = 0 != descriptor.revents & POLLHUP;
        const bool isInvalid = 0 != descriptor & POLLNVAL;

        std::assert(
            !(hasErrorState || peerHasClosed || isInvalid) &&
            "Receive poll failed: Receive socket reported an error"
        );

        const bool hasNewData = 0 != descriptor & POLLIN;

        if (!hasNewData)
            continue;

        can_frame receivedFrame {};
        
        const ssize_t bytesRead =
            read(
                _socketHandle, 
                &receivedFrame, 
                sizeof(receivedFrame)
            );

        if (0 > bytesRead) {
            const bool systemCallInterrupted = (EINTR == errno);
            const bool ressourceUnavailable = (EAGAIN == errno);
            const bool wouldBlock = (EWOULDBLOCK == errno);
            
            if (systemCallInterrupted || ressourceUnavailable || wouldBlock)
                continue;

            std::assert(
                false &&
                "Receive poll failed: Receiving frame failed"
            );
        }

        if (sizeof(receivedFrame) != bytesRead)
            continue;

        const bool isExtendedFormat = 0 != receivedFrame.can_id & CAN_EFF_FLAG; 
        const bool isRequestFrame = 0 != receivedFrame.can_id & CAN_RTR_FLAG;
        const bool exceedsStandardSize = CAN_MAX_DLEN < receivedFrame.can_dlc;
        
        if (isExtendedFormat || isRequestFrame || exceedsStandardSize)
            continue; 

        const uint16_t identifier =
            static_cast<uint16_t>(receivedFrame.can_id & CAN_SFF_MASK);

        if (!_rxFrames.contains(identifier))
            continue;

        forwardReceiveFrame(
            identifier,
            receivedFrame.data,
            receivedFrame.can_dlc
        );
    }
}
