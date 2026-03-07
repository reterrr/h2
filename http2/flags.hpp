//
// Created by yhwach on 2/15/26.
//

#ifndef H2_FLAGS_HPP
#define H2_FLAGS_HPP

#include <cstdint>

#include "definitions.hpp"

namespace http2
{
    struct DataFlags
    {
        bool end_stream = false;
        bool padded = false;
        uint8_t unknown = 0;

        constexpr DataFlags() = default;

        constexpr DataFlags(const bool es, const bool pad, const uint8_t unk)
            : end_stream(es), padded(pad), unknown(unk)
        {
        }
    };

    struct HeadersFlags
    {
        bool end_stream = false;
        bool end_headers = false;
        bool padded = false;
        bool priority = false;
        uint8_t unknown = 0;

        constexpr HeadersFlags() = default;

        constexpr HeadersFlags(const bool es, const bool eh, const bool pad, const bool pri, const uint8_t unk)
            : end_stream(es), end_headers(eh), padded(pad), priority(pri), unknown(unk)
        {
        }
    };

    struct SettingsFlags
    {
        bool ack = false;
        uint8_t unknown = 0;

        constexpr SettingsFlags() = default;

        constexpr SettingsFlags(const bool a, const uint8_t unk)
            : ack(a), unknown(unk)
        {
        }
    };

    struct PushPromiseFlags
    {
        bool end_headers = false;
        bool padded = false;
        uint8_t unknown = 0;

        constexpr PushPromiseFlags() = default;

        constexpr PushPromiseFlags(const bool eh, const bool pad, const uint8_t unk)
            : end_headers(eh), padded(pad), unknown(unk)
        {
        }
    };

    struct PingFlags
    {
        bool ack = false;
        uint8_t unknown = 0;

        constexpr PingFlags() = default;

        constexpr PingFlags(const bool a, const uint8_t unk)
            : ack(a), unknown(unk)
        {
        }
    };

    struct ContinuationFlags
    {
        bool end_headers = false;
        uint8_t unknown = 0;

        constexpr ContinuationFlags() = default;

        constexpr ContinuationFlags(const bool eh, const uint8_t unk)
            : end_headers(eh), unknown(unk)
        {
        }
    };

    struct NoDefinedFlags
    {
        uint8_t raw = 0;

        constexpr NoDefinedFlags() = default;

        constexpr explicit NoDefinedFlags(const uint8_t r)
            : raw(r)
        {
        }
    };

    inline DataFlags decode_data_flags(const uint8_t in)
    {
        return {
            (in & HTTP2_FLAG_END_STREAM) != 0,
            (in & HTTP2_FLAG_PADDED) != 0,
            static_cast<uint8_t>(in & ~static_cast<uint8_t>(HTTP2_FLAG_END_STREAM | HTTP2_FLAG_PADDED)),
        };
    }

    inline HeadersFlags decode_headers_flags(const uint8_t in)
    {
        return {
            (in & HTTP2_FLAG_END_STREAM) != 0,
            (in & HTTP2_FLAG_END_HEADERS) != 0,
            (in & HTTP2_FLAG_PADDED) != 0,
            (in & HTTP2_FLAG_PRIORITY) != 0,
            static_cast<uint8_t>(
                in & ~static_cast<uint8_t>(HTTP2_FLAG_END_STREAM | HTTP2_FLAG_END_HEADERS | HTTP2_FLAG_PADDED |
                    HTTP2_FLAG_PRIORITY)
            ),
        };
    }

    inline SettingsFlags decode_settings_flags(const uint8_t in)
    {
        return {
            (in & HTTP2_FLAG_ACK) != 0,
            static_cast<uint8_t>(in & ~static_cast<uint8_t>(HTTP2_FLAG_ACK)),
        };
    }

    inline PushPromiseFlags decode_push_promise_flags(const uint8_t in)
    {
        return {
            (in & HTTP2_FLAG_END_HEADERS) != 0,
            (in & HTTP2_FLAG_PADDED) != 0,
            static_cast<uint8_t>(
                in & ~static_cast<uint8_t>(HTTP2_FLAG_END_HEADERS | HTTP2_FLAG_PADDED)
            ),
        };
    }

    inline PingFlags decode_ping_flags(const uint8_t in)
    {
        return {
            (in & HTTP2_FLAG_ACK) != 0,
            static_cast<uint8_t>(in & ~static_cast<uint8_t>(HTTP2_FLAG_ACK)),
        };
    }

    inline ContinuationFlags decode_continuation_flags(const uint8_t in)
    {
        return {
            (in & HTTP2_FLAG_END_HEADERS) != 0,
            static_cast<uint8_t>(in & ~static_cast<uint8_t>(HTTP2_FLAG_END_HEADERS)),
        };
    }
}

#endif //H2_FLAGS_HPP
