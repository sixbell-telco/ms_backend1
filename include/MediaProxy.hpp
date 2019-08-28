
#ifndef __PLAY_HANDLER_QOWJFOJQWEFOJQEF__
#define __PLAY_HANDLER_QOWJFOJQWEFOJQEF__

#include "media_functions.hpp"

#include "packedmessage.h"

#include "hmp_backend.pb.h"

#include <boost/asio.hpp>

#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <string>

/*enable_shared_from_this, allows an object that is currently managed by
 * share_ptr named pt to safely generate additional share_ptr instances pt1,
 * pt2, ... that all share ownership of t with pt.
 * Publicly inheriting from enable_shared_from_this<T> provides T with a member
 * function shared_from_this. If an object of type T is managed by a shared_ptr
 * named pt, then calling T::shared_from_this will return a new shared_ptr<T>
 * that shared ownership of t with pt.
 *
 * */

class MediaProxy : public std::enable_shared_from_this<MediaProxy> {
 public:
  MediaProxy(boost::asio::io_service &service);

  boost::asio::ip::tcp::socket &socket();

  void start();

 private:
  void start_read_header();

  void handle_read_header_done(const boost::system::error_code &error);

  void start_read_body(int msg_len);

  void handle_read_body_done(const boost::system::error_code &error);

  void service();

  void prepare_response(const std::shared_ptr<hmp_backend::Request> &req);

 private:
  boost::asio::ip::tcp::socket socket_;
  boost::asio::io_service::strand write_strand_;
  boost::asio::streambuf in_packet_;
  std::vector<uint8_t> readbuf_;
  PackedMessage<hmp_backend::Request> m_packed_request;
  MSFactory *_factory;
};

#endif  //__PLAY_HANDLER_QOWJFOJQWEFOJQEF__
