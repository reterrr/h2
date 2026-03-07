cmake_minimum_required(VERSION 3.5)

project(h2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

find_package(Boost CONFIG REQUIRED)
find_package(OpenSSL CONFIG REQUIRED)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

add_executable(h2
        main.cpp
        http2/http2.h
        session.hpp
        http2/frames.hpp
        http2/frame_type.hpp
        http2/definitions.hpp
        http2/helpers.hpp
        http2/flags.hpp
        http2/padding_store.hpp
        http2/priority_store.hpp
        http2/frame_factory.hpp
        http2/frame_factory_impl.hpp
        http2/frame_factory_impl.cpp
        http2/raw_header.hpp
)

target_link_libraries(h2 PRIVATE Boost::boost ssl crypto)