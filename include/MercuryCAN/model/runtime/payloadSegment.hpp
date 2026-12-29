/**
 * \file    payloadSegment.hpp
 * \brief   Defines the header-only CAN payload segment model.
 * 
 * The PayloadSegment class refers to data of a supported C++ type.
 * AnyPayloadSegment_t provides a variant of supported PayloadSegment
 * specializations, while AllowedPayloadSegmentDataType and
 * AllowedPayloadSegment constrain data and payload segment types, respectively.
 * 
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 * 
 * SPDX-License-Identifier: Apache-2.0 
 */

#ifndef __MERCURYCAN_MODEL_RUNTIME_PAYLOAD_SEGMENT_HPP__
#define __MERCURYCAN_MODEL_RUNTIME_PAYLOAD_SEGMENT_HPP__

#include <type_traits>
#include <variant>

namespace MercuryCAN::Model::Runtime
{

/**
 * \brief   Variant of all data types that can be stored inside a payload segment.
 * 
 * Only the built-in integer and floating-point types listed below are 
 * supported. Booleans, enums, fixed-point values, bit fields, strings, and raw
 * data are not supported as payload segment types; applications can convert
 * them to and from supported types themselves.
 * 
 * \todo    Support defining the meaning of individual bits of a byte.
 * \todo    Support of self-defined structs without use of typecasts. 
 */
typedef std::variant<
    char,
    short,
    int,
    long,
    long long,
    unsigned char,
    unsigned short,
    unsigned int,
    unsigned long,
    unsigned long long,
    float,
    double
> AllowedPayloadSegmentDataTypes_t;


/**
 * \brief   Checks whether a type is contained in a std::variant.
 * 
 * Evaluates to true if TypeToCheck matches at least one of the types contained 
 * in VariantOfValids. Top-level const and volatile qualifiers of TypeToCheck 
 * are ignored.
 * 
 * \tparam  TypeToCheck passes a type to check against the types of the variant. 
 * \tparam  VariantOfValids passes a std::variant containing the allowed types.
 */
template<typename TypeToCheck, typename VariantOfValids>
struct InVariant {};


/**
 * \brief   Specialization for std::variant.
 * 
 * This specialization extracts all types contained in the given variant and 
 * checks whether TypeToCheck matches at least one of them. The types contained 
 * are captured by the parameter pack AllowedDataTypes.
 * 
 * Top-level const and volatile qualifiers are removed from TypeToCheck before 
 * performing the comparisons. Qualifiers of the types contained in the variant 
 * are not removed. 
 * 
 * \tparam  TypeToCheck passes a type to check against the types of the variant. 
 * \tparam  VariantOfValids passes a std::variant containing the allowed types.
 */
template<typename TypeToCheck, typename... AllowedDataTypes>
struct InVariant<TypeToCheck, std::variant<AllowedDataTypes...>>
    : std::disjunction<
          std::is_same<std::remove_cv_t<TypeToCheck>, AllowedDataTypes>...> {};


/**
 * \brief   Concept that constrains a type to the allowed payload segment data
 *          types.
 *
 * A type satisfies this concept if it is contained in the variant represented 
 * by AllowedPayloadSegmentDataTypes_t. The actual type check is performed by
 * InVariant. Top-level const and volatile qualifiers of PayloadSegmentDataType
 * are ignored during the check. This concept can be used to constrain
 * functions, classes, or other
 * templates to payload segment data types supported by the system.
 *
 * \tparam  PayloadSegmentDataType passes a type to check against the allowed
 *          types.
 */
template<typename PayloadSegmentDataType>
concept AllowedPayloadSegmentDataType =
    InVariant<PayloadSegmentDataType, AllowedPayloadSegmentDataTypes_t>::value;


/**
 * \brief   Represents a payload segment containing a pointer to payload data.
 *
 * A PayloadSegment is associated with a specific data type, which must be one
 * of the types allowed by AllowedPayloadSegmentDataType. The PayloadSegment
 * class does not own the referenced data. The caller is responsible for
 * ensuring that the pointed-to
 * object remains valid for the lifetime of the payload segment.
 *
 * \tparam  PayloadSegmentDataType passes the type of the payload segment's data.
 */
template<typename PayloadSegmentDataType>
    requires AllowedPayloadSegmentDataType<PayloadSegmentDataType>
class PayloadSegment
{
public:

    /**
     * \brief   Constructs a payload segment from a pointer to payload data.
     *
     * The pointer is stored internally without taking ownership of the 
     * referenced object. Therefore the data can be present on stack, heap, or 
     * even in .bss / .data sections. It just has to remain valid for the
     * payload segment's lifetime.
     * 
     * \param   payloadDataPtr passes a pointer to the payload segment's data.
     */
    constexpr PayloadSegment(PayloadSegmentDataType* payloadDataPtr)
        : _data(payloadDataPtr) {
    }

    /**
     * \brief   Returns the size of the payload segment's data type.
     *
     * The returned size is the size of PayloadSegmentDataType as reported by
     * the C++ sizeof operator. It does not represent the size of the object referenced
     * by the stored pointer at runtime.
     *
     * \return  Size of PayloadSegmentDataType in bytes.
     */
    std::size_t getDataSize(void) const {
        return sizeof(PayloadSegmentDataType);
    }

    /**
     * \brief   Returns the pointer to the payload segment's data.
     *
     * The payload segment does not transfer ownership of the referenced object.
     * That is, the caller is responsible for ensuring that the pointed-to object
     * remains valid for the lifetime of the payload segment. If not, the runtime will most
     * likely crash when the pointer is dereferenced.
     *
     * \return  Pointer to the associated payload data.
     */
    PayloadSegmentDataType* getDataPtr(void) const {
        return _data;
    }

private:

    /**
     * \brief   Pointer to the associated payload data.
     */
    PayloadSegmentDataType* _data;
};


/**
 * \brief   Maps a data type to its corresponding PayloadSegment type.
 *
 * The primary template creates a PayloadSegment for a single data type. This
 * trait is used by MakePayloadSegmentVariant to construct a type that can
 * represent one or more possible PayloadSegment types.
 *
 * \tparam  DataType passes a data type for which a PayloadSegment type is created.
 */
template<typename DataType>
struct MakePayloadSegmentVariant {

    /**
     * \brief   PayloadSegment type associated with DataType.
     */
    using AnyType = PayloadSegment<DataType>;
};


/**
 * \brief   Specialization of MakePayloadSegmentVariant for std::variant.
 *
 * For a std::variant containing multiple allowed payload segment data types,
 * this specialization creates a corresponding std::variant containing a
 * PayloadSegment for each of those data types. In addition to the regular
 * PayloadSegment<DataType> types, volatile-qualified data types are generated
 * as well.
 *
 * \tparam  DataType passes types contained in the input std::variant.
 *
 * \see     MakePayloadSegmentVariant
 * \see     PayloadSegment
 */
template<typename... DataType>
struct MakePayloadSegmentVariant<std::variant<DataType...>>
{
    /**
     * \brief Variant containing the corresponding PayloadSegment types.
     *
     * For every type DataType contained in the input variant, this variant 
     * contains both PayloadSegment<DataType> and
     * PayloadSegment<volatile DataType>.
     */
    using AnyType = std::variant<
        PayloadSegment<DataType>...,
        PayloadSegment<volatile DataType>...
    >;
};


/**
 * \brief   Variant containing all supported payload segment types.
 *
 * The type is generated from AllowedPayloadSegmentDataTypes_t by
 * MakePayloadSegmentVariant. For every allowed payload segment data type, the
 * variant contains a PayloadSegment for the regular type and a
 * PayloadSegment for its volatile-qualified counterpart.
 */
using AnyPayloadSegment_t =
    MakePayloadSegmentVariant<AllowedPayloadSegmentDataTypes_t>::AnyType;


/**
 * \brief   Concept that constrains a type to the supported PayloadSegment types.
 *
 * A type satisfies this concept if it is contained in AnyPayloadSegment_t. In
 * other words, the concept can be used to determine whether a type represents
 * one of the PayloadSegment specializations supported by the system. This concept is
 * based on InVariant and therefore evaluates to true if PayloadSegmentType
 * matches at least one of the types contained in AnyPayloadSegment_t.
 *
 * \tparam  PayloadSegmentType passes a type to check against the supported types.
 */
template<typename PayloadSegmentType>
concept AllowedPayloadSegment =
    InVariant<PayloadSegmentType, AnyPayloadSegment_t>::value;

}

#endif  //__MERCURYCAN_MODEL_RUNTIME_PAYLOAD_SEGMENT_HPP__
