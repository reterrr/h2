//
// Created by yhwach on 2/17/26.
//

#ifndef H2_RAW_HEADER_HPP
#define H2_RAW_HEADER_HPP
#include <cstdint>

namespace http2
{
    enum class FrameType : uint8_t;

    struct RawHeader final
    {
        uint32_t length;
        FrameType type;
        uint8_t flags;
        uint32_t stream_id; // 1 bit reserved
    };
}

#endif //H2_RAW_HEADER_HPP
