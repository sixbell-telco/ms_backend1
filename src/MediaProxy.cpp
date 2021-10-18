

#include "MediaProxy.hpp"

#include <boost/log/trivial.hpp>
#include <condition_variable>
#include <fstream>

#include "media_functions_bargein.hpp"

MediaProxy::MediaProxy(boost::asio::io_service &service)
    : _socket(service), _write_strand(service) {
    ortp_init();
    _factory = ms_factory_new_with_voip();
}

boost::asio::ip::tcp::socket &MediaProxy::socket() { return _socket; }

void MediaProxy::start(Sessions &sessions) { start_read_header(sessions); }

void MediaProxy::start_read_header(Sessions &sessions) {
    _readbuf.resize(HEADER_SIZE);

    boost::asio::async_read(
        _socket, boost::asio::buffer(_readbuf),
        [me = shared_from_this(), &sessions](
            const boost::system::error_code &ec, size_t bytes_xfer) {
            me->handle_read_header_done(ec, sessions);
        });
}

void MediaProxy::handle_read_header_done(const boost::system::error_code &error,
                                         Sessions &sessions) {
    if (!error) {
        unsigned msg_len = _packed_request.decode_header(_readbuf);
        start_read_body(msg_len, sessions);
    } else if (error.value() == boost::asio::error::eof) {
        BOOST_LOG_TRIVIAL(trace)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "end of file found, socket/connection was closed by the client";
    } else {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "reading header[" << error.message() << "]";
    }
}

void MediaProxy::start_read_body(int msg_len, Sessions &sessions) {
    _readbuf.resize(HEADER_SIZE + msg_len);
    boost::asio::mutable_buffers_1 buf =
        boost::asio::buffer(&_readbuf[HEADER_SIZE], msg_len);

    boost::asio::async_read(
        _socket, buf,
        [me = shared_from_this(), &sessions](
            const boost::system::error_code &ec, size_t bytes_xfer) {
            me->handle_read_body_done(ec, sessions);
        });
}

void MediaProxy::handle_read_body_done(const boost::system::error_code &error,
                                       Sessions &sessions) {
    if (!error) {
        /*service function handles all the logic of the service!!!!, bussiness
         * logic*/
        service(sessions);
        /************/
        /*with this call now we can receive several message over the same tcp/ip
         * connection,
         * if I do not put this call the connection will closed, and the server
         * design will be one connection per request/responsenot really
         * efficient. I REPEAT with this call now the server design in terms of
         * networking, is one connection by API-MR session, this can be change
         * easily now if required*/
        start_read_header(sessions);

    } else {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "reading body[" << error.message() << "]";
    }
}

void MediaProxy::service(Sessions &sessions) {
    // auto req = std::shared_ptr<hmp_backend::Request>(new
    // hmp_backend::Request());
    auto req = std::make_shared<hmp_backend::Request>();
    bool parsedReqWorked = req->ParseFromArray(&_readbuf[HEADER_SIZE],
                                               _readbuf.size() - HEADER_SIZE);

    if (parsedReqWorked) {
        prepare_response(req, sessions);
    }
}

int fileSize(const std::string &file) {
    std::ifstream in(file, std::ios::binary | std::ios::ate);
    return in.tellg();
}

void MediaProxy::prepare_response(
    const std::shared_ptr<hmp_backend::Request> &req, Sessions &sessions) {
    std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);

    std::string value;
    switch (req->type()) {
        case hmp_backend::Request::PLAY: {
            std::ifstream ifile(req->play().file());

            if (ifile && (fileSize(req->play().file()) > 0)) {
                int32_t portRemote = req->port_remote();

                BOOST_LOG_TRIVIAL(trace)
                    << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                    << "[" << req->session_id() << "]start Playing to ip["
                    << req->ip_remote() << "] port[" << portRemote
                    << "] from file[" << req->play().file() << "]";

                if (req->play().bargein()) {
                    if (req->play().dtmf_type() ==
                        hmp_backend::Request_DTMFType_INBAND) {
                        BOOST_LOG_TRIVIAL(trace)
                            << "[" << static_cast<const char *>(__FUNCTION__)
                            << "]"
                            << "[" << req->session_id()
                            << "]barge in true! dtmf inband, listening dtmf on "
                               "ip["
                            << req->ip_local() << "] port[" << req->port_local()
                            << "] bargeinmask[" << req->play().bargein_mask()
                            << "] payloadType[" << req->payload_type() << "]";
                    } else if (req->play().dtmf_type() ==
                               hmp_backend::Request_DTMFType_RFC2833) {
                        const int payloadType = req->payload_type();

                        BOOST_LOG_TRIVIAL(trace)
                            << "[" << static_cast<const char *>(__FUNCTION__)
                            << "]"
                            << "[" << req->session_id()
                            << "]barge in true! dtmf rfc2833, listening dtmf "
                               "on ip["
                            << req->ip_local() << "] port[" << req->port_local()
                            << "] bargeinmask[" << req->play().bargein_mask()
                            << "] payloadType[" << payloadType << "]";
                        async_bargein_rfc2833(sessions, req, _factory, _socket);
                    } else {
                        BOOST_LOG_TRIVIAL(error)
                            << "[" << static_cast<const char *>(__FUNCTION__)
                            << "]"
                            << "barge int true! DTMF not known!";
                    }
                } else {
                    BOOST_LOG_TRIVIAL(trace)
                        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                        << "[" << req->session_id()
                        << "]barge in false! payloadType["
                        << req->payload_type() << "]";

                    net_async_play(sessions, req, _factory, _socket);
                }

            } else {
                BOOST_LOG_TRIVIAL(error)
                    << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                    << "file not found! or empty![" << req->play().file()
                    << "]";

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

        case hmp_backend::Request::MULTI_PLAY: {
            int32_t portRemote = req->port_remote();

            BOOST_LOG_TRIVIAL(trace)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << req->session_id() << "]start MultiPlaying to ip["
                << req->ip_remote() << "] port[" << portRemote
                << "] from file size[" << req->multi_play().files().size()
                << "]";

            net_async_multi_play(sessions, req, _factory, _socket);

            break;
        }

        case hmp_backend::Request::START_DTMF: {
            const int payloadType = req->payload_type();

            BOOST_LOG_TRIVIAL(trace)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << req->session_id() << "]Start DTMF detection from ip["
                << req->ip_local() << "] port[" << req->port_local()
                << "] type of dtmf[" << req->start_dtmf().type()
                << "] payloadType[" << payloadType << "]";

            net_async_start_dtmf_rfc2833(sessions, req, _factory, _socket);
            break;
        }

        case hmp_backend::Request::STOP_DTMF: {
            BOOST_LOG_TRIVIAL(trace)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << req->session_id() << "]stop DTMF detection from ip["
                << req->ip_local() << "] port[" << req->port_local() << "]";

            net_sync_stop_dtmf(sessions, req, _factory, _socket);
            break;
        }

        case hmp_backend::Request::STOP_MEDIA: {
            BOOST_LOG_TRIVIAL(trace)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << req->session_id() << "]stop media from ip["
                << req->ip_local() << "] port[" << req->port_local() << "]";

            net_sync_stop_media(sessions, req, _socket);

            break;
        }

        default:
            BOOST_LOG_TRIVIAL(error)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "unknown request type [" << req->type() << "]";
            break;
    }
}
