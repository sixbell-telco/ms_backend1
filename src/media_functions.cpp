
#include "media_functions.hpp"

#include <boost/log/trivial.hpp>
#include <thread>

#include "RTPPayload.hpp"
#include "UserData.hpp"
#include "callbacks.hpp"
#include "ortp/rtpsession.h"
#include "packedmessage.h"

const int FAIL = -1;
const int SUCCESS = 0;

extern MSFactory *_factory;

void net_async_multi_play(Sessions &sessions,
                          const std::shared_ptr<hmp_backend::Request> &req,
                          MSFactory *factory,
                          boost::asio::ip::tcp::socket &socket) {
    std::thread th([&sessions, req, factory, &socket]() {
        net_sync_multi_play(sessions, req, factory, socket);
    });
    th.detach();
}

void net_async_play(Sessions &sessions,
                    const std::shared_ptr<hmp_backend::Request> &req,
                    MSFactory *factory, boost::asio::ip::tcp::socket &socket) {
    std::thread th([&sessions, req, factory, &socket]() {
        net_sync_play(sessions, req, factory, socket);
    });
    th.detach();
}

void net_async_start_dtmf_rfc2833(
    Sessions &sessions, const std::shared_ptr<hmp_backend::Request> &req,
    MSFactory *factory, boost::asio::ip::tcp::socket &socket) {
    std::thread th([&sessions, req, factory, &socket]() {
        sync_start_dtmf_rfc2833(sessions, req, factory, socket);
    });
    th.detach();
}

void net_sync_multi_play(Sessions &sessions,
                         const std::shared_ptr<hmp_backend::Request> &req,
                         MSFactory *factory,
                         boost::asio::ip::tcp::socket &socket) {
    sync_multi_play(sessions, req, factory);

    std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
    resp->set_type(
        hmp_backend::Response_ResponseType::Response_ResponseType_PLAY_DONE);
    resp->set_session_id(req->session_id());
    std::vector<uint8_t> writebuf;
    PackedMessage<hmp_backend::Response> resp_msg(resp);
    resp_msg.pack(writebuf);

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] answering to api play done";

    try {
        boost::asio::write(socket, boost::asio::buffer(writebuf));
    } catch (std::exception &e) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]["
            << req->session_id() << "]catch[" << e.what() << "]";
    }
}

void net_sync_play(Sessions &sessions,
                   const std::shared_ptr<hmp_backend::Request> &req,
                   MSFactory *factory, boost::asio::ip::tcp::socket &socket) {
    sync_play(sessions, req, factory);

    std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
    resp->set_type(
        hmp_backend::Response_ResponseType::Response_ResponseType_PLAY_DONE);
    resp->set_session_id(req->session_id());
    std::vector<uint8_t> writebuf;
    PackedMessage<hmp_backend::Response> resp_msg(resp);
    resp_msg.pack(writebuf);

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] answering to api play done";

    try {
        boost::asio::write(socket, boost::asio::buffer(writebuf));
    } catch (std::exception &e) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]["
            << req->session_id() << "]catch[" << e.what() << "]";
    }
}

int sync_play(Sessions &sessions,
              const std::shared_ptr<hmp_backend::Request> &req,
              MSFactory *factory) {
    RtpProfile rtp_profile;

    sessions.add(req->session_id());
    auto &data = sessions.get(req->session_id());

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] exist?["
        << sessions.exist(req->session_id()) << "]";

    data->resourceID = req->session_id();

    RTPPayload p{static_cast<RTPPayload>(req->payload_type())};
    switch (p) {
        case RTPPayload::G729: {
            rtp_profile_set_payload(&rtp_profile, req->payload_type(),
                                    &payload_type_g729);
            break;
        }

        case RTPPayload::G711A: {
            rtp_profile_set_payload(&rtp_profile, req->payload_type(),
                                    &payload_type_pcma8000);
            break;
        }

        case RTPPayload::G711U: {
            rtp_profile_set_payload(&rtp_profile, req->payload_type(),
                                    &payload_type_pcmu8000);
            break;
        }

        case RTPPayload::RFC2833: {
            BOOST_LOG_TRIVIAL(error)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << req->session_id()
                << "]RFC2833 type of paylod not compatible with play operation";
            break;
        }
    }

    auto pt{rtp_profile_get_payload(&rtp_profile, req->payload_type())};
    if (pt == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] undefined payload type";
        return FAIL;
    }

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] clock rate[" << pt->clock_rate << "]";

    auto fplayer{ms_factory_create_filter(factory, MS_FILE_PLAYER_ID)};
    if (fplayer == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to get a file player";

        return FAIL;
    }

    auto encoder{ms_factory_create_encoder(factory, pt->mime_type)};
    if (encoder == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to get an encoder";

        return FAIL;
    }

    auto rtpsend{ms_factory_create_filter(factory, MS_RTP_SEND_ID)};
    if (rtpsend == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to get a rtpsend";

        return FAIL;
    }

    /*create RPT session with oRTP */
    auto rtp_session{rtp_session_new(RTP_SESSION_SENDRECV)};
    if (rtp_session == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to get a rtp session";
        return FAIL;
    }

    rtp_session_set_local_addr(rtp_session, "0.0.0.0", req->port_local(), -1);
    rtp_session_set_symmetric_rtp(rtp_session, true);

    rtp_session_set_remote_addr(rtp_session, req->ip_remote().c_str(),
                                req->port_remote());
    rtp_session_set_payload_type(rtp_session, req->payload_type());

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] local port for audio["
        << req->port_local() << "]";

    ms_filter_call_method(rtpsend, MS_RTP_SEND_SET_SESSION, rtp_session);

    auto sr{8000};
    auto wavfile{req->play().file()};

    ms_filter_call_method(fplayer, MS_FILE_PLAYER_OPEN,
                          (void *)wavfile.c_str());
    ms_filter_call_method(encoder, MS_FILTER_SET_SAMPLE_RATE, &sr);

    ms_filter_call_method_noarg(fplayer, MS_FILE_PLAYER_START);

    ms_filter_link(fplayer, 0, encoder, 0);
    ms_filter_link(encoder, 0, rtpsend, 0);

    auto val{0};
    ms_filter_call_method(fplayer, MS_FILTER_GET_SAMPLE_RATE, &val);

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] sample rate[" << val << "]";

    auto ticker{ms_ticker_new()};
    if (ticker == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to create a ticker";

        return FAIL;
    }
    ms_ticker_attach(ticker, fplayer);

    // UserData ud;
    ms_filter_add_notify_callback(fplayer, (MSFilterNotifyFunc)play_filter_cb,
                                  &data, TRUE);
    BOOST_LOG_TRIVIAL(trace)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] waiting...";
    {
        std::unique_lock<std::mutex> lk(data->mx);
        data->cv.wait(lk, [&data] { return data->ready; });
    }
    BOOST_LOG_TRIVIAL(trace)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] cancelled play...";

    ms_ticker_detach(ticker, fplayer);
    /*destroying everything*/
    ms_filter_unlink(fplayer, 0, encoder, 0);
    ms_filter_unlink(encoder, 0, rtpsend, 0);

    if (rtp_session != nullptr) {
        rtp_session_destroy(rtp_session);
    }
    if (fplayer != nullptr) {
        ms_filter_destroy(fplayer);
    }
    if (encoder != nullptr) {
        ms_filter_destroy(encoder);
    }
    if (rtpsend != nullptr) {
        ms_filter_destroy(rtpsend);
    }
    if (ticker != NULL) {
        ms_ticker_destroy(ticker);
    }

    sessions.erase(req->session_id());

    BOOST_LOG_TRIVIAL(trace)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] play finished...";

    return SUCCESS;
}

int sync_multi_play(Sessions &sessions,
                    const std::shared_ptr<hmp_backend::Request> &req,
                    MSFactory *factory) {
    RtpProfile rtp_profile;

    sessions.add(req->session_id());
    auto &data = sessions.get(req->session_id());

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] exist?["
        << sessions.exist(req->session_id()) << "]";

    data->resourceID = req->session_id();

    RTPPayload p{static_cast<RTPPayload>(req->payload_type())};
    switch (p) {
        case RTPPayload::G729: {
            rtp_profile_set_payload(&rtp_profile, req->payload_type(),
                                    &payload_type_g729);
            break;
        }

        case RTPPayload::G711A: {
            rtp_profile_set_payload(&rtp_profile, req->payload_type(),
                                    &payload_type_pcma8000);
            break;
        }

        case RTPPayload::G711U: {
            rtp_profile_set_payload(&rtp_profile, req->payload_type(),
                                    &payload_type_pcmu8000);
            break;
        }

        case RTPPayload::RFC2833: {
            BOOST_LOG_TRIVIAL(error)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << req->session_id()
                << "]RFC2833 type of paylod not compatible with play operation";
            break;
        }
    }

    auto pt{rtp_profile_get_payload(&rtp_profile, req->payload_type())};
    if (pt == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] undefined payload type";
        return FAIL;
    }

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] clock rate[" << pt->clock_rate << "]";

    auto fplayer{ms_factory_create_filter(factory, MS_FILE_PLAYER_ID)};
    if (fplayer == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to get a file player";

        return FAIL;
    }
    auto fplayer1{ms_factory_create_filter(factory, MS_FILE_PLAYER_ID)};
    if (fplayer == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to get a file player";

        return FAIL;
    }

    auto encoder{ms_factory_create_encoder(factory, pt->mime_type)};
    if (encoder == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to get an encoder";

        return FAIL;
    }

    auto rtpsend{ms_factory_create_filter(factory, MS_RTP_SEND_ID)};
    if (rtpsend == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to get a rtpsend";

        return FAIL;
    }

    /*create RPT session with oRTP */
    auto rtp_session{rtp_session_new(RTP_SESSION_SENDRECV)};
    if (rtp_session == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to get a rtp session";
        return FAIL;
    }

    rtp_session_set_local_addr(rtp_session, "0.0.0.0", req->port_local(), -1);
    rtp_session_set_symmetric_rtp(rtp_session, true);

    rtp_session_set_remote_addr(rtp_session, req->ip_remote().c_str(),
                                req->port_remote());
    rtp_session_set_payload_type(rtp_session, req->payload_type());

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] local port for audio["
        << req->port_local() << "]";

    ms_filter_call_method(rtpsend, MS_RTP_SEND_SET_SESSION, rtp_session);

    auto sr{8000};

    std::vector<std::string> wavs;

    wavs.push_back(req->play().file());
    wavs.push_back("123456.wav");
    wavs.push_back(req->play().file());
    wavs.push_back("4.wav");

    ms_filter_call_method(encoder, MS_FILTER_SET_SAMPLE_RATE, &sr);
    ms_filter_link(fplayer, 0, encoder, 0);
    ms_filter_link(encoder, 0, rtpsend, 0);

    for (auto i{0}; i < wavs.size(); ++i) {
        ms_filter_call_method(fplayer, MS_FILE_PLAYER_OPEN,
                              (void *)wavs[i].c_str());

        ms_filter_call_method_noarg(fplayer, MS_FILE_PLAYER_START);

        auto val{0};
        ms_filter_call_method(fplayer, MS_FILTER_GET_SAMPLE_RATE, &val);

        BOOST_LOG_TRIVIAL(info)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] sample rate[" << val << "]";

        auto ticker{ms_ticker_new()};
        if (ticker == nullptr) {
            BOOST_LOG_TRIVIAL(error)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << req->session_id() << "] not able to create a ticker";

            return FAIL;
        }
        ms_ticker_attach(ticker, fplayer);
        ms_filter_add_notify_callback(
            fplayer, (MSFilterNotifyFunc)play_filter_cb, &data, TRUE);

        BOOST_LOG_TRIVIAL(trace)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] playing[" << wavs[i] << "]";
        {
            std::unique_lock<std::mutex> lk(data->mx);
            data->cv.wait(lk, [&data] { return data->ready; });
        }
        BOOST_LOG_TRIVIAL(trace)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] ended playing[" << wavs[i] << "]";

        ms_ticker_detach(ticker, fplayer);

        data->ready = false;
        if (ticker != NULL) {
            ms_ticker_destroy(ticker);
        }
    }

    ms_filter_unlink(fplayer, 0, encoder, 0);
    ms_filter_unlink(encoder, 0, rtpsend, 0);

    if (rtp_session != nullptr) {
        rtp_session_destroy(rtp_session);
    }
    if (fplayer != nullptr) {
        ms_filter_destroy(fplayer);
    }
    if (encoder != nullptr) {
        ms_filter_destroy(encoder);
    }
    if (rtpsend != nullptr) {
        ms_filter_destroy(rtpsend);
    }

    sessions.erase(req->session_id());

    BOOST_LOG_TRIVIAL(trace)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] play finished...";

    return SUCCESS;
}

int sync_start_dtmf_rfc2833(Sessions &sessions,
                            const std::shared_ptr<hmp_backend::Request> &req,
                            MSFactory *factory,
                            boost::asio::ip::tcp::socket &socket) {
    BOOST_LOG_TRIVIAL(trace)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "]";

    sessions.add(req->session_id());
    auto &ud = sessions.get(req->session_id());

    const auto payloadType{static_cast<int>(RTPPayload::RFC2833)};

    auto rtp_profile{new RtpProfile()};
    rtp_profile_set_payload(rtp_profile, payloadType,
                            &payload_type_telephone_event);

    auto rtprecv{ms_factory_create_filter(factory, MS_RTP_RECV_ID)};
    if (rtprecv == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to get a rtprecv";
        return FAIL;
    }

    auto voidsink{ms_factory_create_filter(factory, MS_VOID_SINK_ID)};
    if (voidsink == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to get a void filter";
        return FAIL;
    }

    /*create RPT session with oRTP */
    auto rtp_session{rtp_session_new(RTP_SESSION_RECVONLY)};
    if (rtp_session == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to get rtp session";
        return FAIL;
    }

    auto rtpPort{req->port_local()};
    auto rtpIP{req->ip_local()};

    rtp_session_set_local_addr(rtp_session, rtpIP.c_str(), rtpPort, -1);
    rtp_session_set_recv_payload_type(rtp_session, req->payload_type());
    rtp_session_set_profile(rtp_session, rtp_profile);
    rtp_session_set_payload_type(rtp_session, payloadType);
    /*rtp_session_set_scheduling_mode(rtp_session, 1);
    rtp_session_set_blocking_mode(rtp_session, 1);*/

    ms_filter_call_method(rtprecv, MS_RTP_RECV_SET_SESSION, rtp_session);

    ms_filter_link(rtprecv, 0, voidsink, 0);

    auto ticker{ms_ticker_new()};
    if (ticker == nullptr) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] not able to create a ticker";
        return FAIL;
    }
    ms_ticker_attach(ticker, rtprecv);

    ud->resourceID = req->session_id();
    ud->socket = &socket;

    rtp_session_signal_connect(rtp_session, "telephone-event",
                               (RtpCallback)collect_rtp_cb, &ud);

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] waiting for RFC2833 events ...";
    {
        std::unique_lock<std::mutex> lk(ud->mx);
        ud->cv.wait(lk, [&ud] { return ud->ready; });
    }

    ms_ticker_detach(ticker, rtprecv);
    ms_filter_unlink(rtprecv, 0, voidsink, 0);

    if (rtp_session != nullptr) {
        rtp_session_destroy(rtp_session);
    }
    if (rtprecv != nullptr) {
        ms_filter_destroy(rtprecv);
    }
    if (voidsink != nullptr) {
        ms_filter_destroy(voidsink);
    }
    if (ticker != nullptr) {
        ms_ticker_destroy(ticker);
    }

    return SUCCESS;
}

void sync_stop_dtmf(Sessions &sessions,
                    const std::shared_ptr<hmp_backend::Request> &req) {
    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "]";

    auto &ud = sessions.get(req->session_id());

    {
        std::unique_lock<std::mutex> lk(ud->mx);
        ud->ready = true;
        ud->cv.notify_one();
    }
}

void net_sync_stop_dtmf(Sessions &sessions,
                        const std::shared_ptr<hmp_backend::Request> &req,
                        MSFactory *factory,
                        boost::asio::ip::tcp::socket &socket) {
    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "]";

    sync_stop_dtmf(sessions, req);

    std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
    resp->set_type(hmp_backend::Response_ResponseType::
                       Response_ResponseType_STOP_DTMF_DONE);
    resp->set_session_id(req->session_id());

    std::vector<uint8_t> writebuf;
    PackedMessage<hmp_backend::Response> resp_msg(resp);
    resp_msg.pack(writebuf);
    boost::asio::write(socket, boost::asio::buffer(writebuf));
}

void sync_stop_media(Sessions &sessions,
                     const std::shared_ptr<hmp_backend::Request> &req) {
    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] exist?["
        << sessions.exist(req->session_id()) << "]";

    auto &data = sessions.get(req->session_id());
    auto resourceID = data->resourceID;

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] stopping media in resourceID";

    {
        std::unique_lock<std::mutex> lk(data->mx);
        data->ready = true;
        data->cv.notify_one();
    }
}

void net_sync_stop_media(Sessions &sessions,
                         const std::shared_ptr<hmp_backend::Request> &req,
                         boost::asio::ip::tcp::socket &socket) {
    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "]";

    sync_stop_media(sessions, req);
}
