#ifndef __ASIO_GENERIC_SERVER_QIJFQIWEJFIQWEJF__
#define __ASIO_GENERIC_SERVER_QIJFQIWEJFIQWEJF__

//#include "media_functions.hpp"

#include <boost/asio.hpp>

#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>

template <typename ConnectionHandler>
class AsioGenericServer {
  using shared_handler_t = std::shared_ptr<ConnectionHandler>;

 public:
  AsioGenericServer(int thread_count = 1)
      : thread_count_(thread_count), acceptor_(io_service_) {}

  void start(const std::string ip, const int port) {
    std::cout << "[" << __FUNCTION__ << "]"
              << "ip[" << ip << "] port[" << port << "]";

    auto handler = std::make_shared<ConnectionHandler>(io_service_);

    // set up the acceptor to listen on the tcp port
    boost::asio::ip::tcp::endpoint endpoint(boost::asio::ip::tcp::v4(), port);

    const boost::asio::ip::address_v4 ipv4Address = ipv4Address.from_string(ip);
    endpoint.address(ipv4Address);

    acceptor_.open(endpoint.protocol());
    acceptor_.set_option(boost::asio::ip::tcp::acceptor::reuse_address(true));
    acceptor_.bind(endpoint);
    acceptor_.listen();

    acceptor_.async_accept(handler->socket(), [this, &handler](auto ec) {
      handle_new_connection(handler, ec);
    });

    // start pool of threads toprocess the asio events,
    // every thread call io_service.run() once, to be notified when
    // OS stuff happened
    for (int i = 0; i < thread_count_; ++i) {
      thread_pool_.emplace_back([this] { io_service_.run(); });
    }

    for (auto &thread : thread_pool_) {
      thread.join();
    }
  }

 private:
  void handle_new_connection(shared_handler_t handler,
                             const boost::system::error_code &error) {
    std::cout << "[" << __FUNCTION__ << "]";
    if (error) {
      std::cerr << "[" << __FUNCTION__ << "]"
                << "handling new connection";
      return;
    }

    // handler->start(sessions_);

    auto new_handler = std::make_shared<ConnectionHandler>(io_service_);
    acceptor_.async_accept(new_handler->socket(), [=](auto ec) {
      handle_new_connection(new_handler, ec);
    });
  }

 private:
  int thread_count_;
  std::vector<std::thread> thread_pool_;
  boost::asio::io_service io_service_;
  boost::asio::ip::tcp::acceptor acceptor_;
  // Sessions sessions_;
};

#endif  //__ASIO_GENERIC_SERVER_QIJFQIWEJFIQWEJF__
