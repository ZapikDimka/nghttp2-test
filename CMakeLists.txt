cmake_minimum_required(VERSION 3.16)
project(h2demo CXX)
set(CMAKE_CXX_STANDARD 20)

find_package(Boost REQUIRED COMPONENTS system thread)
find_package(OpenSSL REQUIRED)
find_package(ZLIB REQUIRED)

# де ми поставили nghttp2_asio
set(NGHTTP2_ASIO_INCLUDE_DIR /usr/local/include)
find_library(NGHTTP2_ASIO_LIBRARY nghttp2_asio PATHS /usr/local/lib)
find_library(NGHTTP2_LIBRARY     nghttp2      PATHS /usr/local/lib)

add_executable(h2server server.cpp)
target_include_directories(h2server PRIVATE ${NGHTTP2_ASIO_INCLUDE_DIR})
target_link_libraries(h2server PRIVATE
        ${NGHTTP2_ASIO_LIBRARY}
        ${NGHTTP2_LIBRARY}
        Boost::system Boost::thread
        OpenSSL::SSL OpenSSL::Crypto
        ZLIB::ZLIB
        pthread
)

add_executable(h2client client.cpp
        rst_once.cpp
        rst_once.h)
target_include_directories(h2client PRIVATE ${NGHTTP2_ASIO_INCLUDE_DIR})
target_link_libraries(h2client PRIVATE
        ${NGHTTP2_ASIO_LIBRARY}
        ${NGHTTP2_LIBRARY}
        Boost::system Boost::thread
        OpenSSL::SSL OpenSSL::Crypto
        ZLIB::ZLIB
        pthread
)
