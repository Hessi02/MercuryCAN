#ifndef __MERCURYCAN_DRIVER_SOCKETCAN_DRIVER_HPP__
#define __MERCURYCAN_DRIVER_SOCKETCAN_DRIVER_HPP__

#include <MercuryCAN/driver/driverInterface.hpp>

namespace MercuryCAN::Driver
{

class SocketCanDriver : public DriverInterface
{
public:
    friend DriverInterface;

    ~SocketCanDriver(void);

    virtual void transmit(
        const uint16_t& identifier, 
        const uint8_t* data, 
        const std::size_t& payloadLength
    ) override final;

    virtual void addRxFrame(
        const uint16_t& identifier, 
        const uint8_t& length
    ) override final;
    
    virtual void enterIdleSleep(void) const override final;
    
    virtual void removeRxFrame(const uint16_t& identifier) override final;
    
    virtual void activateTxTimer(void) override final;

private:
    SocketCanDriver(void);
};

}

#endif // __MERCURYCAN_DRIVER_SOCKETCAN_DRIVER_HPP__