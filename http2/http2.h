//
// Created by yhwach on 11/17/25.
//

#ifndef H2_HTTP2_H
#define H2_HTTP2_H

#include <cstdint>
#include <bitset>
#include <cstring>
#include <ios>

#include "frame_factory_impl.hpp"
#include "frame_type.hpp"
#include "helpers.hpp"
#include "raw_header.hpp"

namespace http2
{
    template <FrameType>
    struct h2_type_2_name
    {
    };

    template <>
    struct h2_type_2_name<FrameType::DATA>
    {
        constexpr static auto name = "DATA";
    };

    template <>
    struct h2_type_2_name<FrameType::HEADERS>
    {
        constexpr static auto name = "HEADERS";
    };

    template <>
    struct h2_type_2_name<FrameType::PRIORITY>
    {
        constexpr static auto name = "PRIORITY";
    };

    template <>
    struct h2_type_2_name<FrameType::RST_STREAM>
    {
        constexpr static auto name = "RST_STREAM";
    };

    template <>
    struct h2_type_2_name<FrameType::SETTINGS>
    {
        constexpr static auto name = "SETTINGS";
    };

    template <>
    struct h2_type_2_name<FrameType::PUSH_PROMISE>
    {
        constexpr static auto name = "PUSH_PROMISE";
    };

    template <>
    struct h2_type_2_name<FrameType::PING>
    {
        constexpr static auto name = "PING";
    };

    template <>
    struct h2_type_2_name<FrameType::GOAWAY>
    {
        constexpr static auto name = "GOAWAY";
    };

    template <>
    struct h2_type_2_name<FrameType::WINDOW_UPDATE>
    {
        constexpr static auto name = "WINDOW_UPDATE";
    };

    template <>
    struct h2_type_2_name<FrameType::CONTINUATION>
    {
        constexpr static auto name = "CONTINUATION";
    };

    extern uint32_t peer_max_frame_size;

    template <uint8_t type>
    struct h2_header_trait
    {
        constexpr static auto type_ = static_cast<FrameType>(type);
        constexpr static auto name_ = h2_type_2_name<type_>::name;
    };


    inline uint32_t betoh_len(const uint8_t* in)
    {
        return _betoh<uint32_t, 3>(in);
    }

    inline uint32_t betoh_stream_id(const uint8_t* in)
    {
        return _betoh<uint32_t, 4>(in);
    }

    enum class DecoderStatus
    {
        NoError,
        ProtocolError,
        NotEnoughData
    };

    struct DecoderCtx
    {
        enum class State
        {
            Header,
            Data
        };

        State state_;
        RawHeader current_header_;
        FrameV frame_;
    };


    inline bool check_preface(const std::span<const uint8_t> in)
    {
        return std::memcmp(in.data(), HTTP2_PREFACE, HTTP2_PREFACE_SIZE) == 0;
    }

    [[nodiscard]] inline bool decode_preface(const std::span<const uint8_t> in, FrameStatus& log) noexcept
    {
        if (!check_preface(in))
        {
            log = {Http2Error::CONNECT_ERROR, "Invalid Preface"};
            return false;
        }

        return true;
    }

    [[nodiscard]] inline bool is_expected_preface_size(const uint32_t size) noexcept
    {
        return size >= HTTP2_PREFACE_SIZE;
    }

    [[nodiscard]] bool is_expected_header_size(const uint32_t size) noexcept
    {
        return size >= HTTP2_FRAME_HEADER_SIZE;
    }

    [[nodiscard]]
    bool is_expected_data_size(const uint32_t size, const uint32_t real_size) noexcept
    {
        return real_size >= size;
    }

    bool valid_header(const RawHeader tmp, FrameStatus& log) noexcept
    {
        if (tmp.length > peer_max_frame_size)
        {
            log = {Http2Error::FRAME_SIZE_ERROR, "payload Length exceeds what the receiver allows"};
            return false;
        }

        return true;
    }


    //TODO: consider such things:
    // - should decoder know about at which stream should frame go or what length frame should or not should be
    class Decoder final
    {
    public:
        DecoderCtx ctx_{};

        explicit Decoder(DecoderCtx&& ctx) noexcept
            : ctx_(std::move(ctx))
        {
        }


        [[nodiscard]]
        bool decode_header(const std::span<const uint8_t> in, FrameStatus& log) noexcept
        {
            const auto tmp = RawHeader{
                .length = betoh_len(in.data()),
                .type = frame_type_from_u8(in[3]),
                .flags = in[4],
                .stream_id = betoh_stream_id(in.data() + 5),
            };

            if (!valid_header(tmp, log))
                return false;

            ctx_.current_header_ = tmp;
            return true;
        }

        bool decode_data(const RawHeader header,
                         std::span<const uint8_t> in,
                         FrameV& out_frame,
                         FrameStatus& log) const noexcept
        {
            return std::visit(
                [header, in, &log]<typename T>(T& frame) -> bool
                {
                    return make_frame<T>(header, in.subspan(0, header.length), frame, log);
                },
                out_frame
            );
        }

        bool allocate_frame_base_on_header(RawHeader raw_header, FrameV& frame)
        {
            switch (raw_header.type)
            {
            case FrameType::DATA:
                {
                    frame.emplace<DataFrame>(raw_header);
                    break;
                }
            case FrameType::HEADERS:
                {
                    frame.emplace<HeadersFrame>(raw_header);
                    break;
                }
            case FrameType::PRIORITY:
                {
                    frame.emplace<PriorityFrame>(raw_header);
                    break;
                }
            case FrameType::RST_STREAM:
                {
                    frame.emplace<RstStreamFrame>(raw_header);
                    break;
                }
            case FrameType::SETTINGS:
                {
                    frame.emplace<SettingsFrame>(raw_header);
                    break;
                }
            case FrameType::PUSH_PROMISE:
                {
                    frame.emplace<PushPromiseFrame>(raw_header);
                    break;
                }
            case FrameType::PING:
                {
                    frame.emplace<PingFrame>(raw_header);
                    break;
                }
            case FrameType::GOAWAY:
                {
                    frame.emplace<GoawayFrame>(raw_header);
                    break;
                }
            case FrameType::WINDOW_UPDATE:
                {
                    frame.emplace<WindowUpdateFrame>(raw_header);
                    break;
                }
            case FrameType::CONTINUATION:
                {
                    frame.emplace<ContinuationFrame>(raw_header);
                    break;
                }
            //TODO: macros whether user wants this version
            case FrameType::PRIORITY_UPDATE:
                {
                    frame.emplace<PriorityUpdateFrame>(raw_header);
                    break;
                }
            case FrameType::UNKNOWN:
            default:
                {
                    //TODO: internal log
                    std::cout << '\n' << __FILE__ << ": " << __LINE__ << " Unknown frame type\n";
                    return false;
                }
            }

            return true;
        }

        bool allocate_n_check_frame_base_on_header(RawHeader raw_header, FrameV& frame, FrameStatus& log)
        {
            switch (raw_header.type)
            {
            case FrameType::DATA:
                {
                    // NOTE (RFC): DATA is invalid on stream 0 (connection PROTOCOL_ERROR).
                    // if (raw_header.stream_id == 0)
                    // {
                    //     log = {Http2Error::PROTOCOL_ERROR, "DATA on stream 0"};
                    //     return false;
                    // }

                    frame.emplace<DataFrame>(raw_header);
                    break;
                }
            case FrameType::HEADERS:
                {
                    // NOTE (RFC): HEADERS is invalid on stream 0 (connection PROTOCOL_ERROR).
                    // if (raw_header.stream_id == 0)
                    // {
                    //     log = {Http2Error::PROTOCOL_ERROR, "HEADERS on stream 0"};
                    //     return false;
                    // }

                    frame.emplace<HeadersFrame>(raw_header);
                    break;
                }
            case FrameType::PRIORITY:
                {
                    //TODO: bad it is like global thing
                    // NOTE (RFC): PRIORITY is invalid on stream 0 (connection PROTOCOL_ERROR).
                    // if (raw_header.stream_id == 0)
                    // {
                    //     log = {Http2Error::PROTOCOL_ERROR, "PRIORITY on stream 0"};
                    //     return false;
                    // }

                    if (raw_header.length != HTTP2_PRIORITY_FRAME_SIZE) // == 5
                    {
                        // NOTE (RFC): PRIORITY length != 5 => FRAME_SIZE_ERROR (stream error).
                        log = {Http2Error::FRAME_SIZE_ERROR, "bad length for priority frame"};
                        return false;
                    }
                    frame.emplace<PriorityFrame>(raw_header);

                    break;
                }
            case FrameType::RST_STREAM:
                {
                    // NOTE (RFC): RST_STREAM is invalid on stream 0 (connection PROTOCOL_ERROR).
                    // if (raw_header.stream_id == 0)
                    // {
                    //     log = {Http2Error::PROTOCOL_ERROR, "RST_STREAM on stream 0"};
                    //     return false;
                    // }

                    // NOTE (RFC): RST_STREAM payload length must be 4 (connection FRAME_SIZE_ERROR).
                    if (raw_header.length != 4)
                    {
                        log = {Http2Error::FRAME_SIZE_ERROR, "bad length for RST_STREAM frame"};
                        return false;
                    }

                    frame.emplace<RstStreamFrame>(raw_header);
                    break;
                }
            case FrameType::SETTINGS:
                {
                    // NOTE (RFC): SETTINGS must be on stream 0 (connection PROTOCOL_ERROR).
                    // if (raw_header.stream_id != 0)
                    // {
                    //     log = {Http2Error::PROTOCOL_ERROR, "SETTINGS with non-zero stream id"};
                    //     return false;
                    // }

                    // NOTE (RFC): if ACK is set, length must be 0; otherwise length must be multiple of 6.
                    if ((raw_header.flags & HTTP2_FLAG_ACK) != 0)
                    {
                        if (raw_header.length != 0)
                        {
                            log = {Http2Error::FRAME_SIZE_ERROR, "SETTINGS ACK with non-zero length"};
                            return false;
                        }
                    }
                    else
                    {
                        if (raw_header.length % 6 != 0)
                        {
                            log = {Http2Error::FRAME_SIZE_ERROR, "SETTINGS length not multiple of 6"};
                            return false;
                        }
                    }

                    frame.emplace<SettingsFrame>(raw_header);
                    break;
                }
            case FrameType::PUSH_PROMISE:
                {
                    // NOTE (RFC): PUSH_PROMISE is invalid on stream 0 (connection PROTOCOL_ERROR).
                    // if (raw_header.stream_id == 0)
                    // {
                    //     log = {Http2Error::PROTOCOL_ERROR, "PUSH_PROMISE on stream 0"};
                    //     return false;
                    // }

                    frame.emplace<PushPromiseFrame>(raw_header);
                    break;
                }
            case FrameType::PING:
                {
                    // NOTE (RFC): PING must be on stream 0 (connection PROTOCOL_ERROR).
                    // if (raw_header.stream_id != 0)
                    // {
                    //     log = {Http2Error::PROTOCOL_ERROR, "PING with non-zero stream id"};
                    //     return false;
                    // }

                    // NOTE (RFC): PING payload length must be 8 (connection FRAME_SIZE_ERROR).
                    if (raw_header.length != 8)
                    {
                        log = {Http2Error::FRAME_SIZE_ERROR, "bad length for PING frame"};
                        return false;
                    }

                    frame.emplace<PingFrame>(raw_header);
                    break;
                }
            case FrameType::GOAWAY:
                {
                    // NOTE (RFC): GOAWAY must be on stream 0 (connection PROTOCOL_ERROR).
                    // if (raw_header.stream_id != 0)
                    // {
                    //     log = {Http2Error::PROTOCOL_ERROR, "GOAWAY with non-zero stream id"};
                    //     return false;
                    // }

                    // NOTE (RFC): GOAWAY payload must be at least 8 (last-stream-id + error-code).
                    if (raw_header.length < 8)
                    {
                        log = {Http2Error::FRAME_SIZE_ERROR, "GOAWAY length < 8"};
                        return false;
                    }

                    frame.emplace<GoawayFrame>(raw_header);
                    break;
                }
            case FrameType::WINDOW_UPDATE:
                {
                    // NOTE (RFC): WINDOW_UPDATE payload length must be 4 (connection FRAME_SIZE_ERROR).
                    if (raw_header.length != 4)
                    {
                        log = {Http2Error::FRAME_SIZE_ERROR, "bad length for WINDOW_UPDATE frame"};
                        return false;
                    }

                    frame.emplace<WindowUpdateFrame>(raw_header);
                    break;
                }
            case FrameType::CONTINUATION:
                {
                    // NOTE (RFC): CONTINUATION is invalid on stream 0 (connection PROTOCOL_ERROR).
                    // if (raw_header.stream_id == 0)
                    // {
                    //     log = {Http2Error::PROTOCOL_ERROR, "CONTINUATION on stream 0"};
                    //     return false;
                    // }

                    frame.emplace<ContinuationFrame>(raw_header);
                    break;
                }
            //TODO: macros whether user wants this version
            case FrameType::PRIORITY_UPDATE:
                {
                    // NOTE (RFC 9218): PRIORITY_UPDATE must be on stream 0 (connection PROTOCOL_ERROR).
                    // if (raw_header.stream_id != 0)
                    // {
                    //     log = {Http2Error::PROTOCOL_ERROR, "PRIORITY_UPDATE with non-zero stream id"};
                    //     return false;
                    // }

                    // NOTE (RFC 9218): payload is at least 4 bytes (Prioritized Stream ID) + value.
                    if (raw_header.length < 4)
                    {
                        log = {Http2Error::FRAME_SIZE_ERROR, "PRIORITY_UPDATE length < 4"};
                        return false;
                    }

                    frame.emplace<PriorityUpdateFrame>(raw_header);
                    break;
                }
            case FrameType::UNKNOWN:
            default:
                {
                    // NOTE (RFC): unknown frame types MUST be ignored (discard payload bytes and continue),
                    // except while expecting CONTINUATION for a header block, where ANY other type is PROTOCOL_ERROR.
                    //
                    // Suggested approach:
                    //   - represent this as a lightweight "UnknownFrame" that just skips raw_header.length bytes
                    //   - or set a flag to skip payload without constructing a frame object
                    //
                    // frame.emplace<UnknownFrame>(raw_header);
                    // break;

                    //TODO: internal log
                    std::cout << '\n' << __FILE__ << ": " << __LINE__ << " Unknown frame type\n";
                    return false;
                }
            }

            return true;
        }

        DecoderStatus decode_one(std::span<const uint8_t> in, FrameStatus& log)
        {
            switch (ctx_.state_)
            {
            case DecoderCtx::State::Header:
                {
                    if (!is_expected_header_size(in.size()))
                    {
                        return DecoderStatus::NotEnoughData;
                    }

                    if (!decode_header(in, log))
                    {
                        return DecoderStatus::ProtocolError;
                    }

                    //TODO: consider is it ok here cause de facto it does operate on DATA layer

                    if (!allocate_n_check_frame_base_on_header(ctx_.current_header_, ctx_.frame_, log))
                    {
                        return DecoderStatus::ProtocolError;
                    }

                    ctx_.state_ = DecoderCtx::State::Data;
                    in = in.subspan(HTTP2_FRAME_HEADER_SIZE);
                }

            case DecoderCtx::State::Data:
                {
                    if (!is_expected_data_size(ctx_.current_header_.length, in.size()))
                    {
                        return DecoderStatus::NotEnoughData;
                    }

                    if (!decode_data(ctx_.current_header_, in, ctx_.frame_, log))
                    {
                        return DecoderStatus::ProtocolError;
                    }

                    ctx_.state_ = DecoderCtx::State::Header;
                }
            }

            return DecoderStatus::NoError;
        }

        DecoderStatus decode_stream(std::span<const uint8_t> in, FrameStatus& log, std::vector<FrameV>& ready_stream)
        {
            while (!in.empty())
            {
                const DecoderStatus status = decode(in, log);

                if (status != DecoderStatus::NoError)
                    return status;

                ready_stream.push_back(std::move(ctx_.frame_));
            }

            return DecoderStatus::NoError;
        }

        //TODO: move preface out of here
        DecoderStatus decode(std::span<const uint8_t>& in, FrameStatus& log)
        {
            switch (ctx_.state_)
            {
            case DecoderCtx::State::Header:
                {
                    if (!is_expected_header_size(in.size()))
                    {
                        return DecoderStatus::NotEnoughData;
                    }

                    if (!decode_header(in, log))
                    {
                        return DecoderStatus::ProtocolError;
                    }

                    //TODO: consider is it ok here cause de facto it does operate on DATA layer

                    if (!allocate_n_check_frame_base_on_header(ctx_.current_header_, ctx_.frame_, log))
                    {
                        return DecoderStatus::ProtocolError;
                    }

                    ctx_.state_ = DecoderCtx::State::Data;
                    in = in.subspan(HTTP2_FRAME_HEADER_SIZE);
                }

            case DecoderCtx::State::Data:
                {
                    if (!is_expected_data_size(ctx_.current_header_.length, in.size()))
                    {
                        return DecoderStatus::NotEnoughData;
                    }

                    if (!decode_data(ctx_.current_header_, in, ctx_.frame_, log))
                    {
                        return DecoderStatus::ProtocolError;
                    }

                    ctx_.state_ = DecoderCtx::State::Header;
                    in = in.subspan(ctx_.current_header_.length);
                }
            }

            return DecoderStatus::NoError;
        }

    private:
        Decoder() = default;
    };


    inline std::ostream& operator<<(std::ostream& os, const RawHeader& header)
    {
        return os << "Header length: " << header.length << '\n'
            << "Header type: 0x" << std::hex << std::uppercase
            << to_u8(header.type) << '\n'
            << "Header flags: " << std::bitset<8>(header.flags) << '\n'
            << "Header stream id: " << std::dec << header.stream_id << '\n';
    }
}

#endif //H2_HTTP2_H
