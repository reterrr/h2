//
// Created by yhwach on 2/16/26.
//

#ifndef H2_FRAME_FACTORY_IMPL_HPP
#define H2_FRAME_FACTORY_IMPL_HPP

#include "frame_factory.hpp"
#include "frames.hpp"
#include "frame_type.hpp"
#include "helpers.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

//TODO: rewrite the end of function return ok(log) not needed set and check
//TODO: dont need RawHeader param in here really

namespace http2
{
    constexpr uint32_t read_u32_be(const uint8_t* ptr) noexcept
    {
        return _betoh<uint32_t, 4>(ptr);
    }

    constexpr uint16_t read_u16_be(const uint8_t* ptr) noexcept
    {
        return _betoh<uint16_t, 2>(ptr);
    }

    inline bool fail(FrameStatus& log, const Http2Error ec, const char* msg) noexcept
    {
        log = FrameStatus{ec, msg};
        return false;
    }

    inline bool ok(FrameStatus& log) noexcept
    {
        log = FrameStatus{Http2Error::NO_ERROR, ""};
        return true;
    }

    template <typename FrameT>
    bool make_frame(const RawHeader /*header*/,
                    std::span<const uint8_t> /*payload*/,
                    FrameT& /*out*/,
                    FrameStatus& /*log*/) noexcept
    {
        static_assert(sizeof(FrameT) == 0, "make_frame<FrameT>: missing specialization for this FrameT");
        return false;
    }

    // ---------------------- DATA ----------------------
    template <>
    inline bool make_frame<DataFrame>(const RawHeader header,
                                      std::span<const uint8_t> payload,
                                      DataFrame& out,
                                      FrameStatus& log) noexcept
    {
        const auto flags = decode_data_flags(header.flags);

        size_t i = 0;
        uint8_t padded_len = 0;

        if (flags.padded)
        {
            if (payload.empty())
                return fail(log, Http2Error::FRAME_SIZE_ERROR, "DATA missing Pad Length");

            padded_len = payload[i++];

            if (padded_len > payload.size() - i)
                return fail(log, Http2Error::PROTOCOL_ERROR, "DATA bad Pad Length");
        }

        const auto data_begin = payload.begin() + static_cast<std::ptrdiff_t>(i);
        const auto data_end = payload.end() - static_cast<std::ptrdiff_t>(padded_len);

        std::vector<uint8_t> data(data_begin, data_end);

        std::span<const uint8_t> pad_bytes{};
        if (padded_len != 0)
            pad_bytes = payload.subspan(payload.size() - padded_len, padded_len);

        out.stream_id_ = sid32_mask(header.stream_id);
        out.flags_ = flags;
        out.data_ = std::move(data);
        out.padding_ = PaddingStore(padded_len, pad_bytes);

        return ok(log);
    }

    // ---------------------- HEADERS ----------------------
    template <>
    inline bool make_frame<HeadersFrame>(const RawHeader header,
                                         std::span<const uint8_t> payload,
                                         HeadersFrame& out,
                                         FrameStatus& log) noexcept
    {
        const auto flags = decode_headers_flags(header.flags);

        size_t i = 0;
        uint8_t padded_len = 0;

        if (flags.padded)
        {
            if (payload.empty())
                return fail(log, Http2Error::FRAME_SIZE_ERROR, "HEADERS missing Pad Length");

            padded_len = payload[i++];

            if (padded_len > payload.size() - i)
                return fail(log, Http2Error::PROTOCOL_ERROR, "HEADERS bad Pad Length");
        }

        bool exclusive = false;
        uint32_t dep = 0;
        uint8_t weight = 0;

        if (flags.priority)
        {
            if (payload.size() < i + 5)
                return fail(log, Http2Error::FRAME_SIZE_ERROR, "HEADERS missing PRIORITY fields");

            const uint32_t w = read_u32_be(payload.data() + i);
            exclusive = (w & 0x8000'0000u) != 0;
            dep = (w & 0x7FFF'FFFFu);
            i += 4;
            weight = payload[i++];

            // PROTOCOL: stream can't depend on itself
            if (const uint32_t sid = sid32_mask(header.stream_id); dep == sid)
                return fail(log, Http2Error::PROTOCOL_ERROR, "HEADERS PRIORITY dependency equals stream id");
        }

        if (padded_len > payload.size() - i)
            return fail(log, Http2Error::PROTOCOL_ERROR, "HEADERS bad Pad Length");

        const auto frag_begin = payload.begin() + static_cast<std::ptrdiff_t>(i);
        const auto frag_end = payload.end() - static_cast<std::ptrdiff_t>(padded_len);

        std::vector<uint8_t> frag(frag_begin, frag_end);

        std::span<const uint8_t> pad_bytes{};
        if (padded_len != 0)
            pad_bytes = payload.subspan(payload.size() - padded_len, padded_len);

        out.stream_id_ = sid32_mask(header.stream_id);
        out.flags_ = flags;
        out.padding_ = PaddingStore(padded_len, pad_bytes);
        out.header_block_fragment_ = std::move(frag);

#if defined(HTTP2_STORE_DEPRECATED_PRIORITY)
        PriorityStore pri{};
        pri.exclusive_ = exclusive;
        pri.stream_dependency_ = dep;
        pri.weight_ = weight;
        out.priority_ = pri;
#else
        (void)exclusive;
        (void)dep;
        (void)weight;
#endif

        return ok(log);
    }

    // ---------------------- PRIORITY ----------------------
    template <>
    inline bool make_frame<PriorityFrame>(const RawHeader header,
                                          const std::span<const uint8_t> payload,
                                          PriorityFrame& out,
                                          FrameStatus& log) noexcept
    {
        // PRIORITY payload MUST be exactly 5 bytes.
        if (payload.size() != 5)
            return fail(log, Http2Error::FRAME_SIZE_ERROR, "PRIORITY wrong length (must be 5)");

        const uint32_t w = read_u32_be(payload.data());
        const bool exclusive = (w & 0x8000'0000u) != 0;
        const uint32_t dep = (w & 0x7FFF'FFFFu);
        const uint8_t weight = payload[4];

        const uint32_t sid = sid32_mask(header.stream_id);
        if (dep == sid)
            return fail(log, Http2Error::PROTOCOL_ERROR, "PRIORITY dependency equals stream id");

        out.stream_id_ = sid;
        out.flags_ = NoDefinedFlags{header.flags};
        out.exclusive_ = exclusive;
        out.stream_dependency_ = dep;
        out.weight_ = weight;

        return ok(log);
    }

    // ---------------------- RST_STREAM ----------------------
    template <>
    inline bool make_frame<RstStreamFrame>(const RawHeader header,
                                           const std::span<const uint8_t> payload,
                                           RstStreamFrame& out,
                                           FrameStatus& log) noexcept
    {
        // RST_STREAM payload MUST be exactly 4 bytes.
        if (payload.size() != 4)
            return fail(log, Http2Error::FRAME_SIZE_ERROR, "RST_STREAM wrong length (must be 4)");

        const uint32_t err = read_u32_be(payload.data());

        out.stream_id_ = sid32_mask(header.stream_id);
        out.flags_ = NoDefinedFlags{header.flags};
        out.error_code_ = err;

        return ok(log);
    }

    // ---------------------- SETTINGS ----------------------
    template <>
    inline bool make_frame<SettingsFrame>(const RawHeader header,
                                          const std::span<const uint8_t> payload,
                                          SettingsFrame& out,
                                          FrameStatus& log) noexcept
    {
        const auto flags = decode_settings_flags(header.flags);

        // If ACK is set, payload MUST be empty.
        if (flags.ack && !payload.empty())
            return fail(log, Http2Error::FRAME_SIZE_ERROR, "SETTINGS ACK must have empty payload");

        // If not ACK, payload length MUST be a multiple of 6.
        if (!flags.ack && (payload.size() % 6) != 0)
            return fail(log, Http2Error::FRAME_SIZE_ERROR, "SETTINGS payload length must be multiple of 6");

        std::vector<SettingPair> settings;

        if (!flags.ack)
        {
            settings.reserve(payload.size() / 6);

            for (size_t i = 0; i < payload.size(); i += 6)
            {
                const uint16_t id = read_u16_be(payload.data() + i);
                const uint32_t v = read_u32_be(payload.data() + i + 2);
                settings.emplace_back(id, v);
            }
        }

        out.stream_id_ = sid32_mask(header.stream_id);
        out.flags_ = flags;
        out.settings_ = std::move(settings);

        return ok(log);
    }

    // ---------------------- PUSH_PROMISE ----------------------
    template <>
    inline bool make_frame<PushPromiseFrame>(const RawHeader header,
                                             std::span<const uint8_t> payload,
                                             PushPromiseFrame& out,
                                             FrameStatus& log) noexcept
    {
        const auto flags = decode_push_promise_flags(header.flags);

        size_t i = 0;
        uint8_t padded_len = 0;

        if (flags.padded)
        {
            if (payload.empty())
                return fail(log, Http2Error::FRAME_SIZE_ERROR, "PUSH_PROMISE missing Pad Length");

            padded_len = payload[i++];

            if (padded_len > payload.size() - i)
                return fail(log, Http2Error::PROTOCOL_ERROR, "PUSH_PROMISE bad Pad Length");
        }

        if (payload.size() < i + 4)
            return fail(log, Http2Error::FRAME_SIZE_ERROR, "PUSH_PROMISE missing promised stream id");

        const uint32_t promised = sid32_mask(read_u32_be(payload.data() + i));
        i += 4;

        if (padded_len > payload.size() - i)
            return fail(log, Http2Error::PROTOCOL_ERROR, "PUSH_PROMISE bad Pad Length");

        const auto frag_begin = payload.begin() + static_cast<std::ptrdiff_t>(i);
        const auto frag_end = payload.end() - static_cast<std::ptrdiff_t>(padded_len);

        std::vector<uint8_t> frag(frag_begin, frag_end);

        std::span<const uint8_t> pad_bytes{};
        if (padded_len != 0)
            pad_bytes = payload.subspan(payload.size() - padded_len, padded_len);

        out.stream_id_ = sid32_mask(header.stream_id);
        out.flags_ = flags;
        out.promised_stream_id_ = promised;
        out.padding_ = PaddingStore(padded_len, pad_bytes);
        out.header_block_fragment_ = std::move(frag);

        return ok(log);
    }

    // ---------------------- PING ----------------------
    template <>
    inline bool make_frame<PingFrame>(const RawHeader header,
                                      const std::span<const uint8_t> payload,
                                      PingFrame& out,
                                      FrameStatus& log) noexcept
    {
        // PING payload MUST be exactly 8 bytes.
        if (payload.size() != 8)
            return fail(log, Http2Error::FRAME_SIZE_ERROR, "PING wrong length (must be 8)");

        const auto flags = decode_ping_flags(header.flags);

        std::array<uint8_t, 8> opaque{};
        for (size_t i = 0; i < 8; ++i)
            opaque[i] = payload[i];

        out.stream_id_ = sid32_mask(header.stream_id);
        out.flags_ = flags;
        out.opaque_ = opaque;

        return ok(log);
    }

    // ---------------------- GOAWAY ----------------------
    template <>
    inline bool make_frame<GoawayFrame>(const RawHeader header,
                                        std::span<const uint8_t> payload,
                                        GoawayFrame& out,
                                        FrameStatus& log) noexcept
    {
        // GOAWAY payload MUST be at least 8 bytes.
        if (payload.size() < 8)
            return fail(log, Http2Error::FRAME_SIZE_ERROR, "GOAWAY too short (min 8)");

        const uint32_t last_sid = sid32_mask(read_u32_be(payload.data()));
        const uint32_t err = read_u32_be(payload.data() + 4);

        std::vector<uint8_t> dbg(payload.begin() + 8, payload.end());

        out.stream_id_ = sid32_mask(header.stream_id);
        out.flags_ = NoDefinedFlags{header.flags};
        out.last_stream_id_ = last_sid;
        out.error_code_ = err;
        out.debug_data_ = std::move(dbg);

        return ok(log);
    }

    // ---------------------- WINDOW_UPDATE ----------------------
    template <>
    inline bool make_frame<WindowUpdateFrame>(const RawHeader header,
                                              const std::span<const uint8_t> payload,
                                              WindowUpdateFrame& out,
                                              FrameStatus& log) noexcept
    {
        // WINDOW_UPDATE payload MUST be exactly 4 bytes.
        if (payload.size() != 4)
            return fail(log, Http2Error::FRAME_SIZE_ERROR, "WINDOW_UPDATE wrong length (must be 4)");

        const uint32_t raw = read_u32_be(payload.data());

        // Reserved bit MUST be 0; increment is 31-bit.
        if ((raw & 0x8000'0000u) != 0)
            return fail(log, Http2Error::PROTOCOL_ERROR, "WINDOW_UPDATE reserved bit set");

        const uint32_t inc = (raw & 0x7FFF'FFFFu);

        if (inc == 0)
            return fail(log, Http2Error::PROTOCOL_ERROR, "WINDOW_UPDATE increment is zero");

        out.stream_id_ = sid32_mask(header.stream_id);
        out.flags_ = NoDefinedFlags{header.flags};
        out.window_size_increment_ = inc;

        return ok(log);
    }

    // ---------------------- CONTINUATION ----------------------
    template <>
    inline bool make_frame<ContinuationFrame>(const RawHeader header,
                                              std::span<const uint8_t> payload,
                                              ContinuationFrame& out,
                                              FrameStatus& log) noexcept
    {
        const auto flags = decode_continuation_flags(header.flags);

        std::vector<uint8_t> frag(payload.begin(), payload.end());

        out.stream_id_ = sid32_mask(header.stream_id);
        out.flags_ = flags;
        out.header_block_fragment_ = std::move(frag);

        return ok(log);
    }

    // ---------------------- PRIORITY_UPDATE ----------------------
    template <>
    inline bool make_frame<PriorityUpdateFrame>(const RawHeader header,
                                                std::span<const uint8_t> payload,
                                                PriorityUpdateFrame& out,
                                                FrameStatus& log) noexcept
    {
        if (payload.size() < 4)
            return fail(log, Http2Error::FRAME_SIZE_ERROR, "PRIORITY_UPDATE too short (min 4)");

        const uint32_t psid = sid32_mask(read_u32_be(payload.data()));
        std::vector<uint8_t> value(payload.begin() + 4, payload.end());

        out.flags_ = NoDefinedFlags{header.flags};
        out.stream_id_ = sid32_mask(header.stream_id);
        out.prioritized_stream_id_ = psid;
        out.priority_value_ = std::move(value);

        return ok(log);
    }
} // namespace http2

#endif // H2_FRAME_FACTORY_IMPL_HPP
