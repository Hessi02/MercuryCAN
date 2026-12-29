/**
 * \file    frame.hpp
 * \brief   Defines the CAN frame model and its payload handling.
 *
 * A Frame associates a CAN identifier with non-owning pointers to payload
 * segment data. It serializes payload segments in construction order, reversing
 * the byte order within each value, into a payload of at most eight bytes.
 * Through its MetaObject base, it dispatches registered callbacks before
 * sending, after sending, and after received payload data has been applied.
 * 
 * \copyright Copyright (C) 2026 Luca Hesselbrock
 * 
 * SPDX-License-Identifier: Apache-2.0 
 */

#ifndef __MERCURYCAN_MODEL_RUNTIME_FRAME_HPP__
#define __MERCURYCAN_MODEL_RUNTIME_FRAME_HPP__

#include <MercuryCAN/support/metaObject.hpp>
#include <MercuryCAN/model/runtime/payloadSegment.hpp>

#include <array>
#include <atomic>
#include <utility>
#include <variant>

namespace MercuryCAN::Model::Runtime 
{

/**
 * \brief   Checks whether the given payload segment data types fit into a CAN
 *          payload.
 *
 * The sum of the sizes of all types must not exceed the eight-byte payload
 * limit used by this frame model. This is determined by the maximum data length 
 * of a classic CAN bus. Even though extensions such as CAN FD or CAN XL allow 
 * for more bytes, these methods are not available for the AVR.
 *
 * \tparam  PayloadSegmentDataTypes passes the payload segment data types to
 *          check.
 */
template<typename... PayloadSegmentDataTypes>
concept FitsIntoCanFrame =
    (0 + ... + sizeof(PayloadSegmentDataTypes)) <= 8;

/**
 * \brief   Represents a CAN frame and the payload segments contained in its
 *          payload.
 *
 * A Frame stores an identifier and non-owning references to its payload segment
 * data.
 * The referenced objects must remain valid for the lifetime of the Frame.
 * Payload data is serialized one segment at a time, with each segment's bytes
 * written in reverse order. The total payload size cannot exceed eight bytes as
 * classic CAN is used for transmission. A frame with no segments represents a
 * valid zero-byte payload.
 */
class Frame : public SignalSlot::MetaObject
{
private:
    /**
     * \brief   Creates storage alternatives for the supplied payload segment
     *          counts.
     * 
     * The returned type is a std::variant of std::array<AnyPayloadSegment_t, N>
     * for each N in PayloadSegmentCounts. The arrays are used to store
     * non-owning references to the payload segments contained in a Frame. The
     * variant selects the correct array size at construction time.
     */
    template<std::size_t... PayloadSegmentCounts>
    static auto makePayloadSegmentStorageType(
        std::index_sequence<PayloadSegmentCounts...>
    ) -> std::variant<std::array<AnyPayloadSegment_t, PayloadSegmentCounts>...>;

    /**
     * \brief   Storage alternatives for zero through eight payload segments.
     * 
     * The type is a std::variant of std::array<AnyPayloadSegment_t, N> for each
     * N from zero to eight. The arrays store non-owning references to payload
     * segments contained in a Frame.
     */
    using MakePayloadSegmentStorage_t = decltype(
        makePayloadSegmentStorageType(std::make_index_sequence<9>{})
    );

public:
    /**
     * \brief   Allows derived frames to be destroyed through a base pointer.
     */
    constexpr virtual ~Frame() = default;

    /**
     * \brief   Constructs a frame from its identifier and payload segment
     *          references.
     *
     * Each provided payload segment data type must be allowed by
     * AllowedPayloadSegmentDataType, and
     * the sum of their sizes must fit into the frame's eight-byte payload. The
     * payload segment references are stored internally without taking ownership of the
     * referenced objects. Therefore the data can be present on stack, heap, or 
     * in static storage, but must remain valid for the Frame's lifetime.
     *
     * \tparam  PayloadSegmentDataTypes passes the types of the payload segment
     *          data.
     * \param   identifier passes the CAN identifier for this frame.
     * \param   payloadSegmentPtrPack passes pointers to the payload segment
     *          data objects.
     */
    template<typename... PayloadSegmentDataTypes>
        requires(AllowedPayloadSegmentDataType<PayloadSegmentDataTypes> && ...) &&
                    FitsIntoCanFrame<PayloadSegmentDataTypes...>
    constexpr Frame(const uint16_t identifier,
                      PayloadSegmentDataTypes*... payloadSegmentPtrPack)
        : _payloadSize((0 + ... + sizeof(PayloadSegmentDataTypes))),
          _identifier(identifier),
          _payloadSegments(
              std::in_place_index<sizeof...(PayloadSegmentDataTypes)>,
              std::array<
                  AnyPayloadSegment_t, sizeof...(PayloadSegmentDataTypes)
              >{
                  static_cast<AnyPayloadSegment_t>(
                      PayloadSegment<PayloadSegmentDataTypes>(
                          payloadSegmentPtrPack
                      )
                  )...
              }
          ) {
    }

    /**
     * \brief   Returns the CAN identifier of this frame.
     *
     * \return  CAN identifier supplied to the constructor.
     */
    constexpr uint16_t getIdentifier(void) const {
        return _identifier;
    }

    /**
     * \brief   Returns the combined size of the frame's payload segment data.
     *
     * \return  Payload size in bytes.
     */
    constexpr std::size_t getPayloadSize(void) const {
        return _payloadSize;
    }

    /**
     * \brief   Serializes the current payload segment data into the internal
     *          payload.
     *
     * Each segment's bytes are appended in reverse order. The returned pointer
     * refers to storage owned by this Frame and is overwritten by the next call 
     * to this method.
     *
     * \return  Pointer to the serialized payload buffer.
     */
    unsigned char* getPayloadData(void) {
        uint8_t retWriteIndex = 0;

        std::visit(
            [this, &retWriteIndex](auto& payloadSegmentArray) {
                for (AnyPayloadSegment_t& payloadSegment : payloadSegmentArray)
                    appendPayloadSegment(payloadSegment, retWriteIndex);
            },
            _payloadSegments
        );

        return _payloadBuffer;
    }

    /**
     * \brief   Applies payload bytes to the frame's payload segment data.
     *
     * Bytes are consumed in segment order, and each segment's bytes are read in
     * reverse order. If the input is too short for a segment, processing stops;
     * any earlier segments may already have been updated.
     *
     * \param   data passes the payload bytes to apply.
     * \param   dataLength passes the number of available payload bytes.
     */
    void setPayloadData(
        const uint8_t* data, 
        const std::size_t& dataLength
    ) {
        std::size_t readIndex = 0;

        std::visit(
            [this, data, &dataLength, &readIndex](auto& payloadSegmentArray) {
                for (AnyPayloadSegment_t& payloadSegment : payloadSegmentArray) {
                    if (!applyPayloadSegment(
                            payloadSegment, data, dataLength, readIndex
                        ))
                        return;
                }
            },
            _payloadSegments
        );
    }

    /**
     * \brief   Sets the frame update flag.
     *
     * The flag is not modified automatically by setPayloadData or by frame
     * transmission. Controllers and callers set it explicitly; the Receiver 
     * sets it after processing a matching frame, and awaitFrame clears it
     * before waiting for a frame.
     *
     * \param   flag passes the new flag value.
     */
    void setUpdateFlag(const bool& flag) {
        _updateFlag.store(flag, std::memory_order_release);
    }

    /**
     * \brief   Returns the current frame update flag.
     *
     * The flag has no automatic change-tracking semantics; its meaning depends
     * on how callers set and clear it. This method is thread-safe, but the
     * value may change between calls.
     * 
     * \return  True if the flag is set; otherwise false.
     */
    bool getUpdateFlag(void) const {
        return _updateFlag.load(std::memory_order_acquire);
    }

signals:
    /**
     * \brief   Notifies observers immediately before a frame is sent.
     *
     * The preSend signal is emitted before the payload is transmitted. The use 
     * of this signal is time-critical, so the connected callbacks should be 
     * fast and non-blocking. If possible the 'sent' signal should be used 
     * instead, which is emitted after the payload has been sent.
     * 
     * \param   tickCountMs passes the elapsed tick count in milliseconds.
     */
    void preSend(uint32_t tickCountMs) {
        executeAllCallbacks(this, &Frame::preSend, tickCountMs);
    }    

    /**
     * \brief   Notifies observers after a frame has been sent.
     * 
     * The sent signal is emitted after the payload has been transmitted. It can 
     * be used to trigger actions that depend on the frame being sent, such as 
     * preparation of the following frame payload. It is less time-critical than 
     * preSend, but callbacks still run during transmission cycle processing. 
     * Keep them short and non-blocking; their total execution time must not 
     * exceed 1 millisecond.
     *
     * \param   tickCountMs passes the elapsed tick count in milliseconds.
     */
    void sent(uint32_t tickCountMs) {
        executeAllCallbacks(this, &Frame::sent, tickCountMs);
    }

    /**
     * \brief   Notifies observers after received payload data is applied.
     *
     * The received signal is emitted after the payload has been received and 
     * applied. It can be used to trigger actions that depend on the frame being 
     * received, such as processing of the received data. The callbacks for this 
     * signal must be fast enough to finish before next received frame. Make it 
     * therefore non-blocking and avoid long loops or delays.
     *      
     * \param   tickCountMs passes the elapsed tick count in milliseconds.
     */
    void received(uint32_t tickCountMs) {
        executeAllCallbacks(this, &Frame::received, tickCountMs);
    }

private:
    /**
     * \brief   Appends one payload segment's bytes to the payload buffer.
     *
     * Payload segment bytes are copied to consecutive payload positions,
     * starting at writeIndex, while source bytes are read from last to first.
     * Afterwards, writeIndex points to the next free position.
     *
     * \param   payloadSegment passes the segment whose data is serialized.
     * \param   writeIndex passes the payload write index and updates the next.
     */
    void appendPayloadSegment(
        const AnyPayloadSegment_t& payloadSegment,
        uint8_t& writeIndex
    ) const {
        const std::size_t segmentSize = std::visit(
            [](auto const& value) { return value.getDataSize(); },
            payloadSegment
        );

        const volatile uint8_t* startPtr = std::visit(
            [](auto const& value) -> const volatile uint8_t* {
                return reinterpret_cast<const volatile uint8_t*>(
                    value.getDataPtr()
                );
            }, payloadSegment
        );

        for (std::size_t index = 0; index < segmentSize; index++)
            _payloadBuffer[writeIndex++] = startPtr[segmentSize - 1 - index];
    }

    /**
     * \brief   Applies bytes from the input payload to one payload segment.
     *
     * If the remaining input is shorter than the segment data, no bytes are
     * applied to this segment and false is returned. Otherwise bytes are read in
     * reverse order and readIndex is advanced.
     *
     * \param   payloadSegment passes the segment whose data is updated.
     * \param   data passes the input payload bytes.
     * \param   dataLength passes the total number of available input bytes.
     * \param   readIndex passes the input index and receives the next.
     *
     * \return  True if the payload segment data was fully applied; otherwise
     *          false.
     */
    bool applyPayloadSegment(
        AnyPayloadSegment_t& payloadSegment,
        const uint8_t* data,
        const std::size_t& dataLength,
        std::size_t& readIndex
    ) {
        const std::size_t segmentSize = std::visit(
            [](auto const& value) { return value.getDataSize(); },
            payloadSegment
        );
        
        if (readIndex + segmentSize > dataLength)
            return false;

        volatile uint8_t* startPtr = std::visit(
            [](auto& value) -> volatile uint8_t* {
                return reinterpret_cast<volatile uint8_t*>(
                    value.getDataPtr()
                );
            }, payloadSegment
        );

        for (std::size_t index = 0; index < segmentSize; index++)
            startPtr[segmentSize - 1 - index] = data[readIndex++];
            
        return true;
    }

    /**
     * \brief   Total size of the frame's payload segment data in bytes.
     */
    const uint8_t _payloadSize;

    /**
     * \brief   CAN identifier associated with this frame.
     */
    const uint16_t _identifier;

    /**
     * \brief   Explicitly managed flag indicating a frame update.
     */
    std::atomic<bool> _updateFlag{false};

    /**
     * \brief   Non-owning references to the payload segments contained in this
     *          frame.
     */
    MakePayloadSegmentStorage_t _payloadSegments;

    /**
     * \brief   Internal buffer used to serialize the frame payload.
     *
     * The buffer has the maximum supported CAN payload capacity of eight bytes.
     */
    mutable uint8_t _payloadBuffer[8] = {};
};

}

#endif  //__MERCURYCAN_MODEL_RUNTIME_FRAME_HPP__
