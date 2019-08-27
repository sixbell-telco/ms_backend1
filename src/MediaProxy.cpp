

#include "MediaProxy.hpp"

#include <boost/log/trivial.hpp>

#include <condition_variable>
#include <fstream>

MediaProxy::MediaProxy(boost::asio::io_service &service)
    : socket_(service), write_strand_(service) {}

boost::asio::ip::tcp::socket &MediaProxy::socket() { return socket_; }

void MediaProxy::start() {
  std::cout << "1.5.1\n";
  start_read_header();
}

void MediaProxy::start_read_header() {
  std::cout << "1.6\n";

  readbuf_.resize(HEADER_SIZE);

  boost::asio::async_read(
      socket_, boost::asio::buffer(readbuf_),
      [me = shared_from_this()](const boost::system::error_code &ec,
                                size_t bytes_xfer) {
        me->handle_read_header_done(ec);
      });
}

void MediaProxy::handle_read_header_done(
    const boost::system::error_code &error) {
  if (!error) {
    unsigned msg_len = m_packed_request.decode_header(readbuf_);
    start_read_body(msg_len);
  } else if (error.value() == boost::asio::error::eof) {
    std::cout
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "end of file found, socket/connection was closed by the client";
  } else {
    std::cerr << "[" << static_cast<const char *>(__FUNCTION__) << "]"
              << "reading header[" << error.message() << "]";
  }
}

void MediaProxy::start_read_body(int msg_len) {
  readbuf_.resize(HEADER_SIZE + msg_len);
  boost::asio::mutable_buffers_1 buf =
      boost::asio::buffer(&readbuf_[HEADER_SIZE], msg_len);

  boost::asio::async_read(
      socket_, buf,
      [me = shared_from_this()](const boost::system::error_code &ec,
                                size_t bytes_xfer) {
        me->handle_read_body_done(ec);
      });
}

void MediaProxy::handle_read_body_done(const boost::system::error_code &error) {
  if (!error) {
    /*service function handles all the logic of the service!!!!, bussiness
     * logic*/
    service();
    /************/
    /*with this call now we can receive several message over the same tcp/ip
     * connection,
     * if I do not put this call the connection will closed, and the server
     * design will be one connection per request/responsenot really
     * efficient. I REPEAT with this call now the server design in terms of
     * networking, is one connection by API-MR session, this can be change
     * easily now if required*/
    start_read_header();

  } else {
    std::cerr << "[" << static_cast<const char *>(__FUNCTION__) << "]"
              << "reading body[" << error.message() << "]";
  }
}

void MediaProxy::service() {
  // auto req = std::shared_ptr<hmp_backend::Request>(new
  // hmp_backend::Request());
  auto req = std::make_shared<hmp_backend::Request>();
  bool parsedReqWorked = req->ParseFromArray(&readbuf_[HEADER_SIZE],
                                             readbuf_.size() - HEADER_SIZE);

  if (parsedReqWorked) {
    prepare_response(req);
  }
}

int fileSize(const std::string &file) {
  std::ifstream in(file, std::ios::binary | std::ios::ate);
  return in.tellg();
}

void MediaProxy::prepare_response(
    const std::shared_ptr<hmp_backend::Request> &req) {
  std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);

  std::string value;
  switch (req->type()) {
    case hmp_backend::Request::PLAY: {
      std::ifstream ifile(req->play().file());

      if (ifile && (fileSize(req->play().file()) > 0)) {
        int32_t portRemote = req->port_remote();

        std::cout << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                  << "[" << req->session_id() << "]start Playing to ip["
                  << req->ip_remote() << "] port[" << portRemote
                  << "] from file[" << req->play().file() << "]";

        // const int payloadType = req->payload_type();

        // net_async_play(req, socket_);
        play("127.0.0.1", 6002);

      } else {
        std::cout << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                  << "file not found! or empty![" << req->play().file() << "]";

        /*responding via networking*/
        auto resp = std::make_shared<hmp_backend::Response>();
        resp->set_type(hmp_backend::Response_ResponseType::
                           Response_ResponseType_PLAY_ERROR);
        resp->set_session_id(req->session_id());
        std::vector<uint8_t> writebuf;
        PackedMessage<hmp_backend::Response> resp_msg(resp);
        resp_msg.pack(writebuf);
        boost::asio::write(socket(), boost::asio::buffer(writebuf));
      }
      break;
    }

    default:
      std::cout << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "unknown request type [" << req->type() << "]";
      break;
  }
}
