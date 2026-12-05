#ifndef __MERCURYCAN_EXAMPLE_LTI_SYSTEM_HPP__
#define __MERCURYCAN_EXAMPLE_LTI_SYSTEM_HPP__

#include <MercuryCAN/support/metaObject.hpp>

#include <cstdint>

class System : public SignalSlot::MetaObject
{
public: 
    volatile double output;
    volatile double input;

    void process(uint32_t tickCountMs);
};

#endif  //__MERCURYCAN_EXAMPLE_LTI_SYSTEM_HPP__