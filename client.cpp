#include <iostream>
#include <regex>
#include <string>
#include <nghttp2/asio_http2_client.h>
#include <boost/asio/ssl.hpp>

using namespace nghttp2::asio_http2;
using namespace nghttp2::asio_http2::client;
using boost::asio::ip::tcp;

struct ParsedUrl {
  std::string scheme, host, port, path, origin;
};

static ParsedUrl parse_url(const std::string& url) {
  std::regex re(R"(^(https?)://([^/:]+)(?::(\d+))?(/.*)?$)");
  std::smatch m;
  if (!std::regex_match(url, m, re)) {
    throw std::runtime_error("Bad URL: " + url);
  }
  ParsedUrl pu;
  pu.scheme = m[1];
  pu.host   = m[2];
  pu.port   = m[3].matched ? m[3].str() : (pu.scheme == "https" ? "443" : "8080");
  pu.path   = m[4].matched ? m[4].str() : "/";
  pu.origin = pu.scheme + "://" + pu.host + ":" + pu.port + pu.path;
  return pu;
}

int main(int argc, char* argv[]) {
  std::string url = (argc > 1) ? argv[1] : "http://127.0.0.1:8080/";
  ParsedUrl u = parse_url(url);

  boost::asio::io_service io;
  boost::system::error_code ec;

  std::unique_ptr<session> sess_ptr;

  if (u.scheme == "https") {
    // TLS-клієнт (для локального самопідписаного серта вимикаємо перевірку)
    boost::asio::ssl::context tls(boost::asio::ssl::context::tlsv12_client);
    tls.set_verify_mode(boost::asio::ssl::verify_none);
    sess_ptr = std::make_unique<session>(io, tls, u.host, u.port);
  } else {
    // h2c (prior knowledge)
    sess_ptr = std::make_unique<session>(io, u.host, u.port);
  }

  session& sess = *sess_ptr;

  sess.on_connect([&sess, &u](tcp::resolver::iterator) {
    auto req = sess.submit(std::declval<boost::system::error_code&>(), "GET", u.origin);
    req->on_response([](const response& res) {
      std::cerr << "HTTP/2 " << res.status_code() << "\n";
      for (auto& h : res.header()) {
        std::cerr << h.first << ": " << h.second.value << "\n";
      }
      res.on_data([](const uint8_t* data, std::size_t len) {
        std::cout.write(reinterpret_cast<const char*>(data), len);
      });
    });
    req->on_close([&sess](uint32_t) { sess.shutdown(); });
  });

  sess.on_error([](const boost::system::error_code& e) {
    std::cerr << "session error: " << e.message() << "\n";
  });

  io.run();
  return 0;
}
