#ifndef __MERCURYCAN_DRIVER_SOCKETCAN_DRIVER_HPP__
#define __MERCURYCAN_DRIVER_SOCKETCAN_DRIVER_HPP__

#include <MercuryCAN/driver/driverInterface.hpp>

#include <string>
#include <thread>

namespace MercuryCAN::Controller 
{

class Receiver;

}

namespace MercuryCAN::Driver 
{

class SocketCanDriver : public DriverInterface
{
public:
    friend DriverInterface;
    
    virtual void transmit(
        const uint16_t& identifier,
        const uint8_t* data,
        const std::size_t& payloadLength
    ) override final;

    virtual void addRxFrame(
        const uint16_t& identifier, 
        const uint8_t& length
    ) override final;

    virtual void removeRxFrame(const uint16_t& identifier) override final;
    
    virtual void activateTxTimer(void) override final;

private:
    SocketCanDriver(void);

	bool createSocket(void);
		
	bool lookupInterface(
		const std::string& interface, 
		int& index
	) const;

	bool bindSocket(
		const int& socketHandle,
		const int& interfaceIndex
	) const;

	int _socketHandle = -1;
    std::thread _txTimerThread;
};

}

#endif  //__MERCURYCAN_DRIVER_SOCKETCAN_DRIVER_HPP__
