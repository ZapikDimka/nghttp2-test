#include <iostream>
#include <string>
#include <chrono>
#include <nghttp2/asio_http2_client.h>
#include <boost/asio.hpp>

using namespace nghttp2::asio_http2;
using namespace nghttp2::asio_http2::client;
using boost::asio::ip::tcp;

int main(int argc, char* argv[]) {
    std::string url = (argc > 1) ? argv[1] : "http://127.0.0.1:8080/";
    boost::asio::io_service io;
    boost::system::error_code ec;

    // h2c (без TLS). Для https потрібен ssl::context.
    session sess(io, "127.0.0.1", "8080");

    sess.on_connect([&](tcp::resolver::iterator) {
      auto req = sess.submit(ec, "GET", url);
      // Відразу скасовуємо (згенерує RST_STREAM із кодом CANCEL).
      boost::asio::post(io, [req] { req->cancel(); });
      req->on_close([&](uint32_t) { sess.shutdown(); });
    });

    sess.on_error([](const boost::system::error_code& e) {
      std::cerr << "session error: " << e.message() << "\n";
    });

    io.run();
    return 0;
}

