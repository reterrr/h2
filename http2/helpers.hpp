//
// Created by yhwach on 2/12/26.
//

#ifndef H2_HELPERS_HPP
#define H2_HELPERS_HPP

#include <cstdint>
#include <utility>

namespace http2
{
    template <std::unsigned_integral T, size_t bytes_num>
    constexpr T _betoh(const uint8_t* in)
    {
        static_assert(bytes_num >= 1 && bytes_num <= sizeof(T));

        return []<size_t... Num>(const uint8_t* in, std::index_sequence<Num...>)
        {
            return ((static_cast<T>(in[Num] << ((bytes_num - 1 - Num) * 8))) | ...);
        }(in, std::make_index_sequence<bytes_num>{});
    }

    //TODO: check in RFC whether last bit is set it is ok
    constexpr uint32_t sid32_mask(const uint32_t v) noexcept
    {
        return v & 0x7fffffffu;
    }
}
#endif //H2_HELPERS_HPP
