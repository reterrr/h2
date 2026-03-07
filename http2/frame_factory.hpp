//
// Created by yhwach on 2/15/26.
//

#ifndef H2_FRAME_FACTORY_HPP
#define H2_FRAME_FACTORY_HPP

#include "definitions.hpp"

namespace http2
{
    struct RawHeader;
    class PriorityUpdateFrame;
    class ContinuationFrame;
    class WindowUpdateFrame;
    class GoawayFrame;
    class PingFrame;
    class PushPromiseFrame;
    class SettingsFrame;
    class RstStreamFrame;
    class PriorityFrame;
    class HeadersFrame;
    class DataFrame;


    struct FrameStatus
    {
        Http2Error code{};
        const char* what{};
        [[nodiscard]] constexpr bool ok() const noexcept { return code == Http2Error::NO_ERROR; }

        static FrameStatus UnsupportedFrameType;
    };
}

#endif //H2_FRAME_FACTORY_HPP
