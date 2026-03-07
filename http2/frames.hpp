//
// Created by yhwach on 2/12/26.
//

#ifndef H2_FRAMES_HPP
#define H2_FRAMES_HPP

#include <array>
#include <cstdint>
#include <utility>
#include <variant>
#include <vector>

#include "flags.hpp"
#include "padding_store.hpp"
#include "priority_store.hpp"
#include "raw_header.hpp"

namespace http2
{
    class DataFrame final
    {
    public:
        DataFlags flags_{};
        uint32_t stream_id_ = 0;
        std::vector<uint8_t> data_{};
        PaddingStore padding_{};

        DataFrame() = default;

        explicit DataFrame(RawHeader header) noexcept
            : flags_(decode_data_flags(header.flags))
              , stream_id_(header.stream_id)
        {
            data_.reserve(header.length);

#if defined(HTTP2_STORE_PADDING)
            if (flags_.padded)
                padding_.padding_data_.reserve(header.length); // exect padlen known only after parsing
#endif
        }

        DataFrame(const DataFlags flags,
                  const uint32_t stream_id,
                  std::vector<uint8_t> data,
                  const PaddingStore& padding)
            : flags_(flags)
              , stream_id_(stream_id)
              , data_(std::move(data))
              , padding_(padding)
        {
        }
    };

    class HeadersFrame final
    {
    public:
        HeadersFlags flags_{};
        uint32_t stream_id_ = 0;
        PaddingStore padding_{};
#if defined(HTTP2_STORE_DEPRECATED_PRIORITY)
        PriorityStore priority_{};
#endif
        std::vector<uint8_t> header_block_fragment_{};

        HeadersFrame() = default;

        explicit HeadersFrame(RawHeader header) noexcept
            : flags_(decode_headers_flags(header.flags))
              , stream_id_(header.stream_id)
        {
            header_block_fragment_.reserve(header.length);

#if defined(HTTP2_STORE_PADDING)
            if (flags_.padded)
                padding_.padding_data_.reserve(header.length); // exact padlen known only after parsing
#endif
        }

        HeadersFrame(const uint32_t stream_id,
                     const HeadersFlags flags,
                     std::vector<uint8_t> header_block_fragment,
                     const PaddingStore& padding
#if defined(HTTP2_STORE_DEPRECATED_PRIORITY)
                     , const PriorityStore& priority
#endif
        )
            : flags_(flags)
              , stream_id_(stream_id)
              , padding_(padding)
#if defined(HTTP2_STORE_DEPRECATED_PRIORITY)
            , priority_(priority)
#endif
              , header_block_fragment_(std::move(header_block_fragment))
        {
        }
    };

    class PriorityFrame final
    {
    public:
        NoDefinedFlags flags_{};
        uint32_t stream_id_ = 0;
        bool exclusive_ = false;
        uint32_t stream_dependency_ = 0;
        uint8_t weight_ = 0;

        PriorityFrame() = default;

        explicit PriorityFrame(const RawHeader header) noexcept
            : flags_(NoDefinedFlags{header.flags})
              , stream_id_(header.stream_id)
        {
        }

        PriorityFrame(const uint32_t stream_id,
                      const NoDefinedFlags flags,
                      const bool exclusive,
                      const uint32_t stream_dependency,
                      const uint8_t weight)
            : flags_(flags)
              , stream_id_(stream_id)
              , exclusive_(exclusive)
              , stream_dependency_(stream_dependency)
              , weight_(weight)
        {
        }
    };

    class RstStreamFrame final
    {
    public:
        NoDefinedFlags flags_{};
        uint32_t stream_id_ = 0;
        uint32_t error_code_ = 0;

        RstStreamFrame() = default;

        explicit RstStreamFrame(const RawHeader header) noexcept
            : flags_(NoDefinedFlags{header.flags})
              , stream_id_(header.stream_id)
        {
        }

        RstStreamFrame(const uint32_t stream_id,
                       const NoDefinedFlags flags,
                       const uint32_t error_code)
            : flags_(flags)
              , stream_id_(stream_id)
              , error_code_(error_code)
        {
        }
    };

    struct SettingPair final
    {
        uint16_t id_ = 0;
        uint32_t value_ = 0;

        constexpr SettingPair() = default;

        constexpr SettingPair(const uint16_t id, const uint32_t value)
            : id_(id)
              , value_(value)
        {
        }
    };

    class SettingsFrame final
    {
    public:
        SettingsFlags flags_{};
        uint32_t stream_id_ = 0;
        std::vector<SettingPair> settings_{};

        SettingsFrame() = default;

        explicit SettingsFrame(const RawHeader header) noexcept
            : flags_(decode_settings_flags(header.flags))
              , stream_id_(header.stream_id)
        {
            settings_.reserve(header.length / 6);
        }

        SettingsFrame(const uint32_t stream_id,
                      const SettingsFlags flags,
                      std::vector<SettingPair> settings)
            : flags_(flags)
              , stream_id_(stream_id)
              , settings_(std::move(settings))
        {
        }
    };

    class PushPromiseFrame final
    {
    public:
        PushPromiseFlags flags_{};
        uint32_t stream_id_ = 0;
        uint32_t promised_stream_id_ = 0;
        PaddingStore padding_{};
        std::vector<uint8_t> header_block_fragment_{};

        PushPromiseFrame() = default;

        explicit PushPromiseFrame(RawHeader header) noexcept
            : flags_(decode_push_promise_flags(header.flags))
              , stream_id_(header.stream_id)
        {
            header_block_fragment_.reserve(header.length);

#if defined(HTTP2_STORE_PADDING)
            if (flags_.padded)
                padding_.padding_data_.reserve(header.length); // exact padlen known only after parsing
#endif
        }

        PushPromiseFrame(const uint32_t stream_id,
                         const PushPromiseFlags flags,
                         const uint32_t promised_stream_id,
                         std::vector<uint8_t> header_block_fragment,
                         const PaddingStore& padding)
            : flags_(flags)
              , stream_id_(stream_id)
              , promised_stream_id_(promised_stream_id)
              , padding_(padding)
              , header_block_fragment_(std::move(header_block_fragment))
        {
        }
    };

    class PingFrame final
    {
    public:
        PingFlags flags_{};
        uint32_t stream_id_ = 0;
        std::array<uint8_t, 8> opaque_{}; // zero-initialized

        PingFrame() = default;

        explicit PingFrame(const RawHeader header) noexcept
            : flags_(decode_ping_flags(header.flags))
              , stream_id_(header.stream_id)
        {
        }

        PingFrame(const uint32_t stream_id,
                  const PingFlags flags,
                  const std::array<uint8_t, 8>& opaque)
            : flags_(flags)
              , stream_id_(stream_id)
              , opaque_(opaque)
        {
        }
    };

    class GoawayFrame final
    {
    public:
        NoDefinedFlags flags_{};
        uint32_t stream_id_ = 0;
        uint32_t last_stream_id_ = 0;
        uint32_t error_code_ = 0;
        std::vector<uint8_t> debug_data_{};

        GoawayFrame() = default;

        explicit GoawayFrame(const RawHeader header) noexcept
            : flags_(NoDefinedFlags{header.flags})
              , stream_id_(header.stream_id)
        {
            if (header.length > 8)
                debug_data_.reserve(header.length - 8);
        }

        GoawayFrame(const uint32_t stream_id,
                    const NoDefinedFlags flags,
                    const uint32_t last_stream_id,
                    const uint32_t error_code,
                    std::vector<uint8_t> debug_data)
            : flags_(flags)
              , stream_id_(stream_id)
              , last_stream_id_(last_stream_id)
              , error_code_(error_code)
              , debug_data_(std::move(debug_data))
        {
        }
    };

    class WindowUpdateFrame final
    {
    public:
        NoDefinedFlags flags_{};
        uint32_t stream_id_ = 0;
        uint32_t window_size_increment_ = 0;

        WindowUpdateFrame() = default;

        explicit WindowUpdateFrame(const RawHeader header) noexcept
            : flags_(NoDefinedFlags{header.flags})
              , stream_id_(header.stream_id)
        {
        }

        WindowUpdateFrame(const uint32_t stream_id,
                          const NoDefinedFlags flags,
                          const uint32_t window_size_increment)
            : flags_(flags)
              , stream_id_(stream_id)
              , window_size_increment_(window_size_increment)
        {
        }
    };

    class ContinuationFrame final
    {
    public:
        ContinuationFlags flags_{};
        uint32_t stream_id_ = 0;
        std::vector<uint8_t> header_block_fragment_{};

        ContinuationFrame() = default;

        explicit ContinuationFrame(const RawHeader header) noexcept
            : flags_(decode_continuation_flags(header.flags))
              , stream_id_(header.stream_id)
        {
            header_block_fragment_.reserve(header.length);
        }

        ContinuationFrame(const uint32_t stream_id,
                          const ContinuationFlags flags,
                          std::vector<uint8_t> header_block_fragment)
            : flags_(flags)
              , stream_id_(stream_id)
              , header_block_fragment_(std::move(header_block_fragment))
        {
        }
    };

    class PriorityUpdateFrame final
    {
    public:
        NoDefinedFlags flags_{};
        uint32_t stream_id_ = 0;
        uint32_t prioritized_stream_id_ = 0;
        std::vector<uint8_t> priority_value_{};

        PriorityUpdateFrame() = default;

        explicit PriorityUpdateFrame(const RawHeader header) noexcept
            : flags_(NoDefinedFlags{header.flags})
              , stream_id_(header.stream_id)
        {
            if (header.length > 4)
                priority_value_.reserve(header.length - 4);
        }

        PriorityUpdateFrame(const NoDefinedFlags flags,
                            const uint32_t stream_id,
                            const uint32_t prioritized_stream_id,
                            std::vector<uint8_t> priority_value)
            : flags_(flags)
              , stream_id_(stream_id)
              , prioritized_stream_id_(prioritized_stream_id)
              , priority_value_(std::move(priority_value))
        {
        }
    };

    class UnknownFrame {};

    typedef std::variant<
        DataFrame,
        HeadersFrame,
        PriorityFrame,
        RstStreamFrame,
        SettingsFrame,
        PushPromiseFrame,
        PingFrame,
        GoawayFrame,
        WindowUpdateFrame,
        ContinuationFrame,
        PriorityUpdateFrame,
        UnknownFrame
    > FrameV;
}

#endif // H2_FRAMES_HPP
