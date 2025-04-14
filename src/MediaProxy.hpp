
#ifndef __PLAY_HANDLER_QOWJFOJQWEFOJQEF__
#define __PLAY_HANDLER_QOWJFOJQWEFOJQEF__

#include <boost/asio.hpp>
#include <functional>
#include <map>
#include <memory>
#include <string>

#include "Sessions.hpp"
#include "hmp_backend.pb.h"
#include "media_functions.hpp"
#include "packedmessage.h"
#include "src/persistent_stats.hpp"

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
  ~MediaProxy();

  boost::asio::ip::tcp::socket &socket();

  void start(Sessions &sessions, stats_tracker_t *tracker);

private:
  void start_read_header(Sessions &sessions, stats_tracker_t *tracker);

  void handle_read_header_done(const boost::system::error_code &error,
                               Sessions &sessions, stats_tracker_t *tracker);

  void start_read_body(int msg_len, Sessions &sessions,
                       stats_tracker_t *tracker);

  void handle_read_body_done(const boost::system::error_code &error,
                             Sessions &sessions, stats_tracker_t *tracker);

  void service(Sessions &sessions, stats_tracker_t *tracker);

  void prepare_response(const std::shared_ptr<hmp_backend::Request> &req,
                        Sessions &sessions, stats_tracker_t *tracker);

private:
  boost::asio::ip::tcp::socket _socket;
  boost::asio::io_service::strand _write_strand;
  boost::asio::streambuf _in_packet;
  std::vector<uint8_t> _readbuf;
  PackedMessage<hmp_backend::Request> _packed_request;
  MSFactory *_factory;
};

#endif //__PLAY_HANDLER_QOWJFOJQWEFOJQEF__
