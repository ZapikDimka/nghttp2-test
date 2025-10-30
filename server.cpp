#include <iostream>
#include <string>
#include <nghttp2/asio_http2_server.h>
#include <boost/asio/ssl.hpp>

using namespace nghttp2::asio_http2;
using namespace nghttp2::asio_http2::server;

int main(int argc, char* argv[]) {
  std::string addr = "127.0.0.1";
  std::string port = "8080";
  bool use_tls = false;
  std::string cert_file, key_file;

  // Дуже простий парсер аргументів:
  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    if (a == "--addr" && i + 1 < argc) { addr = argv[++i]; }
    else if (a == "--port" && i + 1 < argc) { port = argv[++i]; }
    else if (a == "--tls" && i + 2 < argc) {
      use_tls = true; cert_file = argv[++i]; key_file = argv[++i];
    }
  }

  http2 server;

  // GET /
  server.handle("/", [](const request& req, const response& res) {
    (void)req;
    res.write_head(200, {{"content-type", {"text/plain"}}});
    res.end("hello, http/2\n");
  });

  // POST/PUT /echo — віддаємо тіло назад (echo)
  server.handle("/echo", [](const request& req, const response& res) {
    std::string body;
    req.on_data([&](const uint8_t* data, std::size_t len) {
      body.append(reinterpret_cast<const char*>(data), len);
    });
    req.on_end([&, hdr = req.header()]() {
      std::string ctype = "application/octet-stream";
      auto it = hdr.find("content-type");
      if (it != hdr.end()) ctype = it->second.value;
      res.write_head(200, {{"content-type", {ctype}}});
      res.end(body);
    });
  });

  // 404
  server.handle_not_found([](const request& req, const response& res) {
    (void)req;
    res.write_head(404, {{"content-type", {"text/plain"}}});
    res.end("not found\n");
  });

  boost::system::error_code ec;

  if (use_tls) {
    boost::asio::ssl::context tls(boost::asio::ssl::context::tlsv12);
    tls.use_certificate_chain_file(cert_file);
    tls.use_private_key_file(key_file, boost::asio::ssl::context::pem);

    std::cerr << "https (h2) listening on " << addr << ":" << port << "\n";
    if (server.listen_and_serve(ec, tls, addr, port)) {
      std::cerr << "error: " << ec.message() << "\n";
      return 1;
    }
  } else {
    std::cerr << "h2c listening on " << addr << ":" << port << "\n";
    if (server.listen_and_serve(ec, addr, port)) {
      std::cerr << "error: " << ec.message() << "\n";
      return 1;
    }
  }

  return 0;
}
