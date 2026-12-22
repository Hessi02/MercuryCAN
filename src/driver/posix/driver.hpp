#ifndef __MERCURYCAN_DRIVER_POSIX_DRIVER_HPP__
#define __MERCURYCAN_DRIVER_POSIX_DRIVER_HPP__

#ifdef __MERCURYCAN_USE_POSIX_DRIVER

#include <MercuryCAN/driver/driverInterface.hpp>

namespace MercuryCAN::Controller 
{

class Receiver;

}

namespace MercuryCAN::Driver 
{

class PosixDriver : public DriverInterface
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

    virtual void enterIdleSleep(void) const override final;

    virtual void removeRxFrame(const uint16_t& identifier) override final;
    
    virtual void activateTxTimer(void) override final;

private:
    PosixDriver(void);
};

}

#endif

#endif  //__MERCURYCAN_DRIVER_POSIX_DRIVER_HPP__

