//
// Created by yhwach on 11/17/25.
//

#include <iostream>
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/coroutine2/coroutine.hpp>

#include "session.hpp"
#include "http2/http2.h"

using namespace boost::asio;

namespace http2
{
    uint32_t peer_max_frame_size = 1024;
}

int main(int argc, char* argv[])
{
    io_context context;
    ssl::context ssl_context{ssl::context_base::tls_server};

    ssl_context.use_certificate_chain_file("/home/yhwach/server.crt");
    ssl_context.use_private_key_file("/home/yhwach/server.key", ssl::context::file_format::pem);

    ip::tcp::acceptor acceptor{context, ip::tcp::endpoint{ip::tcp::v4(), 8080}};

    ip::tcp::socket socket{context};
    acceptor.accept(socket);

    ssl::stream<ip::tcp::socket> tls_stream(std::move(socket), ssl_context);
    tls_stream.handshake(ssl::stream_base::server);

    std::vector<uint8_t> v(1024);
    size_t size;

    for (;;)
    {
        boost::system::error_code ec;
        size = tls_stream.read_some(boost::asio::buffer(v), ec);
        (void)ec;
        if (http2::is_expected_preface_size(size))
        {
            goto out;
        }
    }
out:
    if (!http2::check_preface(std::span(v)))
    {
        std::cerr << "bad preface " << std::endl;
        return 1;
    }

    //TODO: poor design bytes from first packet are not
    Session session{
        std::make_pair(v.begin() + HTTP2_PREFACE_SIZE, v.begin() + static_cast<ptrdiff_t>(size)), std::move(tls_stream)
    };
    session.start();

    // if (!http2::check_preface(buff, size))
    // {
    //     std::cout << "Bad Preface";
    //     std::exit(EXIT_FAILURE);
    // }
    //
    // auto ptr{buff};
    // auto end{buff + size};
    //
    // ptr += HTTP2_PREFACE_SIZE;
    //
    // for (size_t frame_size = 0, left_size = size - HTTP2_PREFACE_SIZE; ptr < end; ptr += frame_size)
    // {
    //     if (left_size < 9)
    //     {
    //         std::cout << "Show me extra part" << std::endl;
    //         break;
    //     }
    //
    //     header.length = http2::betoh_len(ptr);
    //     header.type = ptr[3];
    //     header.flags = ptr[4];
    //     header.stream_id = http2::betoh_stream_id(ptr + 5);
    //
    //     frame_size = 9 + header.length;
    //
    //     std::cout << header << '\n';
    // }

    context.run();

    return 0;
}
