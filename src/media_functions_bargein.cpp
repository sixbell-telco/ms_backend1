
#include "media_functions_bargein.hpp"
#include "RTPPayload.hpp"
#include "callbacks.hpp"
#include "packedmessage.h"

#include <mediastreamer2/msfileplayer.h>
#include <mediastreamer2/msrtp.h>

#include <thread>

void async_bargein_rfc2833(Sessions &sessions,
                           const std::shared_ptr<hmp_backend::Request> &req,
                           MSFactory *factory,
                           boost::asio::ip::tcp::socket &socket) {
  std::cout << "[" << req->session_id() << "] [async_bargein_rfc2833]\n";

  std::thread th([&sessions, req, factory, &socket]() {
    BargeinSession bs;
    bs.resourceID = req->session_id();
    bs.bargeinMask = req->play().bargein_mask();

    std::thread playWorker(
        [req, factory, &bs]() { sync_play_bargein(req, factory, bs); });

    std::thread dtmfWorker([&sessions, req, factory, &bs]() {
      sync_start_dtmf_bargein_rfc2833(sessions, req, factory, bs);
    });

    std::cout << "[" << req->session_id() << "]waiting for workers...\n";

    playWorker.join();

    std::cout << "[" << req->session_id() << "]play done!!!!\n";

    dtmfWorker.join();

    std::cout << "[" << req->session_id() << "]dtmf done!!!!\n";

    std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
    auto playDone = new (hmp_backend::Response_PlayDone);

    playDone->set_bargein_digit(bs.bargeinDigit);
    resp->set_allocated_play_done(playDone);
    resp->set_type(
        hmp_backend::Response_ResponseType::Response_ResponseType_PLAY_DONE);
    resp->set_session_id(req->session_id());

    std::vector<uint8_t> writebuf;
    PackedMessage<hmp_backend::Response> resp_msg(resp);
    resp_msg.pack(writebuf);
    boost::asio::write(socket, boost::asio::buffer(writebuf));
  });
  th.detach();
}

int sync_play_bargein(const std::shared_ptr<hmp_backend::Request> &req,
                      MSFactory *factory, BargeinSession &bs) {
  std::cout << "[" << req->session_id() << "] [sync_play_bargein] playing to["
            << req->ip_remote() << ":" << req->port_remote() << "]\n";
  RtpProfile rtp_profile;

  auto p{static_cast<RTPPayload>(req->payload_type())};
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
      std::cerr
          << "RFC2833 type of paylod not compatible with play operation\n";
      break;
    }
  }

  auto pt{rtp_profile_get_payload(&rtp_profile, req->payload_type())};
  if (pt == nullptr) {
    std::cerr << "[ERROR] undefined payload type\n";
    return -1;
  }

  std::cout << "clock rate[" << pt->clock_rate << "]\n";

  auto fplayer{ms_factory_create_filter(factory, MS_FILE_PLAYER_ID)};
  if (fplayer == nullptr) {
    std::cerr << "[ERROR] not able to get a file player\n";
    return -1;
  }

  auto encoder{ms_factory_create_encoder(factory, pt->mime_type)};
  if (encoder == nullptr) {
    std::cerr << "[ERROR] not able to get an encoder\n";
    return -1;
  }

  auto rtpsend{ms_factory_create_filter(factory, MS_RTP_SEND_ID)};
  if (rtpsend == nullptr) {
    std::cerr << "[ERROR] not able to get a rtpsend\n";
    return -1;
  }

  /*create RPT session with oRTP */
  auto rtp_session{rtp_session_new(RTP_SESSION_SENDONLY)};
  if (rtp_session == nullptr) {
    std::cerr << "[ERROR] not able to get a rtp session\n";
    return -1;
  }

  rtp_session_set_remote_addr(rtp_session, req->ip_remote().c_str(),
                              req->port_remote());
  rtp_session_set_payload_type(rtp_session, req->payload_type());

  ms_filter_call_method(rtpsend, MS_RTP_SEND_SET_SESSION, rtp_session);

  auto sr{8000};
  auto wavfile{req->play().file()};

  ms_filter_call_method(fplayer, MS_FILE_PLAYER_OPEN, (void *)wavfile.c_str());
  ms_filter_call_method(encoder, MS_FILTER_SET_SAMPLE_RATE, &sr);

  ms_filter_call_method_noarg(fplayer, MS_FILE_PLAYER_START);

  ms_filter_link(fplayer, 0, encoder, 0);
  ms_filter_link(encoder, 0, rtpsend, 0);

  auto val{0};
  ms_filter_call_method(fplayer, MS_FILTER_GET_SAMPLE_RATE, &val);
  std::cout << "sample rate[" << val << "]\n";

  auto ticker{ms_ticker_new()};
  if (ticker == nullptr) {
    std::cerr << "[ERROR] not able to create a ticker\n";
    return -1;
  }
  ms_ticker_attach(ticker, fplayer);

  ms_filter_add_notify_callback(
      fplayer, static_cast<MSFilterNotifyFunc>(play_bargein_filter_cb), &bs,
      TRUE);

  std::cout << "[" << req->session_id()
            << "] blocked waiting for end of play\n";
  {
    std::unique_lock<std::mutex> lk(bs.mx);
    bs.cv.wait(lk, [&bs] { return bs.ready; });
  }

  std::cout << "[" << req->session_id()
            << "] unblocked, destroying play infrastructure\n";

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
  if (ticker != nullptr) {
    ms_ticker_destroy(ticker);
  }

  return 0;
}

int sync_start_dtmf_bargein_rfc2833(
    Sessions &sessions, const std::shared_ptr<hmp_backend::Request> &req,
    MSFactory *factory, BargeinSession &bs) {
  std::cout << "[" << req->session_id()
            << "] [sync_start_dtmf_bargein_rfc2833] reveiving rfc2833 on["
            << req->ip_local() << ":" << req->port_local() << "]\n";

  const auto payloadType{96};

  auto rtp_profile{new RtpProfile()};
  rtp_profile_set_payload(rtp_profile, payloadType,
                          &payload_type_telephone_event);

  auto rtprecv{ms_factory_create_filter(factory, MS_RTP_RECV_ID)};
  if (rtprecv == nullptr) {
    std::cerr << "[ERROR] not able to get a rtprecv\n";
    return -1;
  }

  auto voidsink{ms_factory_create_filter(factory, MS_VOID_SINK_ID)};
  if (voidsink == nullptr) {
    std::cerr << "[ERROR] not able to get a void filter\n";
    return -1;
  }

  /*create RPT session with oRTP */
  auto rtp_session{rtp_session_new(RTP_SESSION_RECVONLY)};
  if (rtp_session == nullptr) {
    std::cerr << "[ERROR] not able to get a rtp session\n";
    return -1;
  }

  /*this hast to be dynamic from the request bargein play*/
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
    std::cerr << "[ERROR] not able to create a ticker\n";
    return -1;
  }
  ms_ticker_attach(ticker, rtprecv);

  rtp_session_signal_connect(rtp_session, "telephone-event",
                             reinterpret_cast<RtpCallback>(bargein_rtp_cb),
                             &bs);

  std::cout << "waiting for bargein event\n";
  {
    std::unique_lock<std::mutex> lk(bs.mx);
    bs.cv.wait(lk, [&bs] { return bs.ready; });
  }
  std::cout
      << "waiting for bargein event done, destroying rfc2833 infrastructure\n";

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

  return 0;
}