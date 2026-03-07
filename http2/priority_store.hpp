//
// Created by yhwach on 2/15/26.
//

#ifndef H2_PRIORITY_HPP
#define H2_PRIORITY_HPP
#include <cstdint>

namespace http2
{
    struct PriorityStore final
    {
        bool exclusive_;
        uint32_t stream_dependency_;
        uint8_t weight_;
    };
}
#endif //H2_PRIORITY_HPP
