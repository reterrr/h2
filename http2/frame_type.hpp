//
// Created by yhwach on 2/12/26.
//

#ifndef H2_FRAME_TYPE_HPP
#define H2_FRAME_TYPE_HPP

#include <cstdint>
#if !defined(HTTP2_NO_OPTIONAL)
#include <optional>
#endif

#include "definitions.hpp"

namespace http2
{
    enum class FrameType : uint8_t
    {
        DATA = HTTP2_DATA_TYPE,
        HEADERS = HTTP2_HEADERS_TYPE,
        PRIORITY = HTTP2_PRIORITY_TYPE,
        RST_STREAM = HTTP2_RST_STREAM_TYPE,
        SETTINGS = HTTP2_SETTINGS_TYPE,
        PUSH_PROMISE = HTTP2_PUSH_PROMISE_TYPE,
        PING = HTTP2_PING_TYPE,
        GOAWAY = HTTP2_GOAWAY_TYPE,
        WINDOW_UPDATE = HTTP2_WINDOW_UPDATE_TYPE,
        CONTINUATION = HTTP2_CONTINUATION_TYPE,

        PRIORITY_UPDATE = HTTP2_PRIORITY_UPDATE_TYPE,
        UNKNOWN = 0xFF
    };

    constexpr uint8_t to_u8(FrameType frameType)
    {
        return static_cast<uint8_t>(frameType);
    }

    constexpr FrameType frame_type_from_u8(const uint8_t v)
    {
        switch (v)
        {
        case static_cast<std::uint8_t>(FrameType::DATA): return FrameType::DATA;
        case static_cast<std::uint8_t>(FrameType::HEADERS): return FrameType::HEADERS;
        case static_cast<std::uint8_t>(FrameType::PRIORITY): return FrameType::PRIORITY;
        case static_cast<std::uint8_t>(FrameType::RST_STREAM): return FrameType::RST_STREAM;
        case static_cast<std::uint8_t>(FrameType::SETTINGS): return FrameType::SETTINGS;
        case static_cast<std::uint8_t>(FrameType::PUSH_PROMISE): return FrameType::PUSH_PROMISE;
        case static_cast<std::uint8_t>(FrameType::PING): return FrameType::PING;
        case static_cast<std::uint8_t>(FrameType::GOAWAY): return FrameType::GOAWAY;
        case static_cast<std::uint8_t>(FrameType::WINDOW_UPDATE): return FrameType::WINDOW_UPDATE;
        case static_cast<std::uint8_t>(FrameType::CONTINUATION): return FrameType::CONTINUATION;
        case static_cast<std::uint8_t>(FrameType::PRIORITY_UPDATE): return FrameType::PRIORITY_UPDATE;
        default: return FrameType::UNKNOWN;
        }
    }

#if !defined(HTTP2_NO_OPTIONAL)
    constexpr std::optional<FrameType> try_to_frame_type(const uint8_t v)
    {
        FrameType frameType = frame_type_from_u8(v);
        if (frameType == FrameType::UNKNOWN)
            return std::nullopt;
        return frameType;
    }
#endif
}
#endif //H2_FRAME_TYPE_HPP
