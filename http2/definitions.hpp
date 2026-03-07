#ifndef H2_DEFINITIONS_HPP
#define H2_DEFINITIONS_HPP

#include <cstdint>

/// \file definitions.hpp
/// \brief HTTP/2 wire constants (frame types, flags, settings IDs, error codes).

// NOTE: Macros are global (not namespaced), even if you place them in a namespace.
// If you want true namespacing, replace these with inline constexpr / enum class.

/** @name Connection Preface
 *  @{ */
#define HTTP2_PREFACE        "PRI * HTTP/2.0\r\n\r\nSM\r\n\r\n"
#define HTTP2_PREFACE_SIZE   24u
/** @} */

/** @name Frame Header
 *  @{ */
#define HTTP2_FRAME_HEADER_SIZE 9u

// Offsets within the 9-byte frame header
#define HTTP2_OFF_LENGTH   0u  // 3 bytes: [0..2]
#define HTTP2_OFF_TYPE     3u  // 1 byte
#define HTTP2_OFF_FLAGS    4u  // 1 byte
#define HTTP2_OFF_STREAMID 5u  // 4 bytes: [5..8]
/** @} */

/** @name Frame Length Limits
 *  @{ */
// Length field is 24-bit => max payload length is 2^24 - 1
#define HTTP2_MAX_FRAME_PAYLOAD_LEN  16777215u  // 0x00FF'FFFF

// SETTINGS_MAX_FRAME_SIZE range (RFC): 2^14 .. 2^24-1
#define HTTP2_MIN_MAX_FRAME_SIZE     16384u
#define HTTP2_MAX_MAX_FRAME_SIZE     HTTP2_MAX_FRAME_PAYLOAD_LEN

// Default value of SETTINGS_MAX_FRAME_SIZE before SETTINGS is received
#define HTTP2_DEFAULT_MAX_FRAME_SIZE 16384u
/** @} */

/** @name Stream Identifier Masks
 *  @{ */
#define HTTP2_STREAM_ID_MASK   0x7FFF'FFFFu
#define HTTP2_RESERVED_BIT_MASK 0x8000'0000u
/** @} */

/** @name Frame Types
 *  @{ */
#define HTTP2_DATA_TYPE          0x00
#define HTTP2_HEADERS_TYPE       0x01
#define HTTP2_PRIORITY_TYPE      0x02
#define HTTP2_RST_STREAM_TYPE    0x03
#define HTTP2_SETTINGS_TYPE      0x04
#define HTTP2_PUSH_PROMISE_TYPE  0x05
#define HTTP2_PING_TYPE          0x06
#define HTTP2_GOAWAY_TYPE        0x07
#define HTTP2_WINDOW_UPDATE_TYPE 0x08
#define HTTP2_CONTINUATION_TYPE  0x09

// Extension (RFC 9218)
#define HTTP2_PRIORITY_UPDATE_TYPE 0x10
/** @} */

/** @name Common Flag Bits (meaning depends on frame type)
 *  @{ */
// 0x01: END_STREAM on DATA/HEADERS; ACK on SETTINGS/PING
#define HTTP2_FLAG_END_STREAM  0x01
#define HTTP2_FLAG_ACK         0x01

// 0x04: END_HEADERS on HEADERS/PUSH_PROMISE/CONTINUATION
#define HTTP2_FLAG_END_HEADERS 0x04

// 0x08: PADDED on DATA/HEADERS/PUSH_PROMISE
#define HTTP2_FLAG_PADDED      0x08

// 0x20: PRIORITY on HEADERS (deprecated semantics, but still parsed)
#define HTTP2_FLAG_PRIORITY    0x20
/** @} */

/** @name SETTINGS Identifiers
 *  @{ */
#define HTTP2_SETTINGS_HEADER_TABLE_SIZE      0x1
#define HTTP2_SETTINGS_ENABLE_PUSH            0x2
#define HTTP2_SETTINGS_MAX_CONCURRENT_STREAMS 0x3
#define HTTP2_SETTINGS_INITIAL_WINDOW_SIZE    0x4
#define HTTP2_SETTINGS_MAX_FRAME_SIZE         0x5
#define HTTP2_SETTINGS_MAX_HEADER_LIST_SIZE   0x6
/** @} */

/** @name Error Codes (RST_STREAM / GOAWAY)
 *  @{ */
#define HTTP2_NO_ERROR            0x0
#define HTTP2_PROTOCOL_ERROR      0x1
#define HTTP2_INTERNAL_ERROR      0x2
#define HTTP2_FLOW_CONTROL_ERROR  0x3
#define HTTP2_SETTINGS_TIMEOUT    0x4
#define HTTP2_STREAM_CLOSED       0x5
#define HTTP2_FRAME_SIZE_ERROR    0x6
#define HTTP2_REFUSED_STREAM      0x7
#define HTTP2_CANCEL              0x8
#define HTTP2_COMPRESSION_ERROR   0x9
#define HTTP2_CONNECT_ERROR       0xA
#define HTTP2_ENHANCE_YOUR_CALM   0xB
#define HTTP2_INADEQUATE_SECURITY 0xC
#define HTTP2_HTTP_1_1_REQUIRED   0xD
/** @} */


enum class Http2Error : uint8_t
{
    NO_ERROR = HTTP2_NO_ERROR,
    PROTOCOL_ERROR = HTTP2_PROTOCOL_ERROR,
    INTERNAL_ERROR = HTTP2_INTERNAL_ERROR,
    FLOW_CONTROL_ERROR = HTTP2_FLOW_CONTROL_ERROR,
    SETTINGS_TIMEOUT = HTTP2_SETTINGS_TIMEOUT,
    STREAM_CLOSED = HTTP2_STREAM_CLOSED,
    FRAME_SIZE_ERROR = HTTP2_FRAME_SIZE_ERROR,
    REFUSED_STREAM = HTTP2_REFUSED_STREAM,
    CANCEL = HTTP2_CANCEL,
    COMPRESSION_ERROR = HTTP2_COMPRESSION_ERROR,
    CONNECT_ERROR = HTTP2_CONNECT_ERROR,
    ENHANCE_YOUR_CALM = HTTP2_ENHANCE_YOUR_CALM,
    INADEQUATE_SECURITY = HTTP2_INADEQUATE_SECURITY,
    HTTP_1_1_REQUIRED = HTTP2_HTTP_1_1_REQUIRED,
};

#define HTTP2_PRIORITY_FRAME_SIZE 5u

#endif // H2_DEFINITIONS_HPP
