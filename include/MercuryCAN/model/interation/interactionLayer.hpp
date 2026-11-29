#ifndef __MERCURYCAN_MODEL_INTERACTION_INTERACTIONLAYER_HPP__
#define __MERCURYCAN_MODEL_INTERACTION_INTERACTIONLAYER_HPP__

#include <string_view>

#include <MercuryCAN/model/configuration/database.hpp>

namespace MercuryCAN::Model::Interaction
{

class InteractionLayer
{
public:
    consteval static void configureFrom(
        const Configuration::Database& dbc,
        const std::string_view& nodeName
    )

    static void activate(void) {

    }

    template<typename T>
    static void setSignal(
        const std::string_view& fullQualifier, 
        const T& value
    ) {

    }

    template<typename T>
    static T getSignal(
        const std::string_view& fullQualifier
    ) {

    } 

    static void addOnMessageReceivedCallback(
        const std::string_view& fullQualifier, 
        void(*callback)(uint32_t)
    ) {

    }

    static void addOnMessageSentCallback(
        const std::string_view& fullQualifier,
        void(*callback)(uint32_t)
    ) {

    }

    static void addOnMessagePreSendCallback(
        const std::string_view& fullQualifier,
        void(*callback)(uint32_t)
    ) {

    }
};

}

#endif //__MERCURYCAN_MODEL_INTERACTION_INTERACTIONLAYER_HPP__