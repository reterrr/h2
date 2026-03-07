//
// Created by yhwach on 12/20/25.
//

#ifndef H2_SESSION_HPP
#define H2_SESSION_HPP
#include <fstream>
#include <iostream>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl/stream.hpp>

#include "http2/http2.h"


inline void compact_to_front(std::vector<uint8_t>& buffer,
                             const std::span<const uint8_t> remaining)
{
    const uint8_t* begin = buffer.data();
    const uint8_t* p = remaining.data();
    const size_t len = remaining.size();

    if (begin == p)
        return;

    std::memmove(buffer.data(), p, len);
    buffer.resize(len);
}

class Session final
{
    using stream_type = boost::asio::ssl::stream<boost::asio::ip::tcp::socket>;
    using iterator_type = std::vector<uint8_t>::iterator;

    std::vector<uint8_t> buffer_;
    stream_type connection_; //TODO: init it

public:
    Session(const std::pair<iterator_type, iterator_type>& p_it,
            stream_type&& connection)
        : buffer_(p_it.first, p_it.second),
          connection_(std::move(connection))
    {
    }

    void start()
    {
        http2::Decoder decoder{
            http2::DecoderCtx{
                http2::DecoderCtx::State::Header,
                {},
                {}
            }
        };

        std::array<uint8_t, 2048> data{};
        boost::system::error_code ec;
        http2::FrameStatus log;
        for (;;)
        {
            const size_t size = connection_.read_some(boost::asio::buffer(data), ec); // blocking
            if (ec)
            {
            }


            buffer_.append_range(std::ranges::subrange(data.begin(), data.begin() + size));

            std::span<const uint8_t> tmp(buffer_.begin(), buffer_.end());
            std::vector<http2::FrameV> frames;

            switch (decoder.decode_stream(tmp, log, frames))
            {
            case http2::DecoderStatus::NoError:
                buffer_.clear();
                break;
            case http2::DecoderStatus::ProtocolError:
                std::cout << "Protocol error occurred" << std::endl;
                std::terminate();
                break;
            case http2::DecoderStatus::NotEnoughData:
                compact_to_front(buffer_, tmp);
                break;
            }
            std::cout << frames.capacity();
        }
    }
};

#endif //H2_SESSION_HPP
