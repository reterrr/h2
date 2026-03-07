//
// Created by yhwach on 2/15/26.
//

#ifndef H2_PADDING_HPP
#define H2_PADDING_HPP
#include <cstdint>
#include <span>
#include <vector>

namespace http2
{
    struct EmptyPadding
    {
    };

#if defined(HTTP2_STORE_PADDING)
    using PadBytes = std::vector<uint8_t>;
#else
    using PadBytes = EmptyPadding;
#endif

    //TODO: optimize if padding_data_ is set we dont need padding_length_
    struct PaddingStore final
    {
        uint8_t padding_length_;
        [[no_unique_address]] PadBytes padding_data_;

        constexpr PaddingStore() noexcept = default;

        PaddingStore(const uint8_t padding_length,
                     std::span<const uint8_t> padding_data)
            : padding_length_(padding_length)
        {
#if defined(HTTP2_STORE_PADDING)
            padding_data_.assign(padding_data.begin(), padding_data.end());
#else
            (void)padding_data;
#endif
        }
    };
}
#endif //H2_PADDING_HPP
