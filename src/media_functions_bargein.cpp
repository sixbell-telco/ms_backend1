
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
    std::condition_variable cv;
    std::mutex mx;
    bool ready = false;
    UserData dataS;
    dataS.resourceID = req->session_id();
    dataS.bargeinDigit = -1;
    dataS.bargein = true;

    std::thread playWorker([req, factory, &cv, &mx, &ready, &dataS]() {
      sync_play_bargein(req, factory, cv, mx, ready, dataS);
    });

    std::thread dtmfWorker(
        [&sessions, req, factory, &socket, &cv, &mx, &ready, &dataS]() {
          sync_start_dtmf_bargein_rfc2833(sessions, req, factory, socket, cv,
                                          mx, ready, dataS);
        });

    std::cout << "[" << req->session_id() << "]waiting for workers...\n";

    playWorker.join();

    std::cout << "[" << req->session_id() << "]play done!!!!["
              << /*dataS.secondaryLoop*/ 0 << "]";

    dtmfWorker.join();

    std::cout << "[" << req->session_id() << "]dtmf done!!!!";

    std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
    auto playDone = new (hmp_backend::Response_PlayDone);

    playDone->set_bargein_digit(dataS.bargeinDigit);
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
                      MSFactory *factory, std::condition_variable &cv,
                      std::mutex &mx, bool &ready, UserData &dataS) {
  std::cout << "[" << req->session_id() << "] [sync_play_bargein]\n";
  RtpProfile rtp_profile;

  RTPPayload p = static_cast<RTPPayload>(req->payload_type());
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
  }

  PayloadType *pt = rtp_profile_get_payload(&rtp_profile, req->payload_type());
  if (pt == NULL) {
    std::cerr << "[ERROR] undefined payload type\n";
    return -1;
  }

  std::cout << "clock rate[" << pt->clock_rate << "]\n";

  MSFilter *fplayer = ms_factory_create_filter(factory, MS_FILE_PLAYER_ID);
  if (fplayer == NULL) {
    std::cerr << "[ERROR] not able to get a file player\n";
    return -1;
  }

  MSFilter *encoder = ms_factory_create_encoder(factory, pt->mime_type);
  if (encoder == NULL) {
    std::cerr << "[ERROR] not able to get an encoder\n";
    return -1;
  }

  MSFilter *rtpsend = ms_factory_create_filter(factory, MS_RTP_SEND_ID);
  if (rtpsend == NULL) {
    std::cerr << "[ERROR] not able to get a rtpsend\n";
    return -1;
  }

  /*create RPT session with oRTP */
  RtpSession *rtp_session = rtp_session_new(RTP_SESSION_SENDONLY);
  if (rtp_session == NULL) {
    std::cerr << "[ERROR] not able to get a rtp session\n";
    return -1;
  }

  rtp_session_set_remote_addr(rtp_session, req->ip_remote().c_str(),
                              req->port_remote());
  rtp_session_set_payload_type(rtp_session, req->payload_type());

  ms_filter_call_method(rtpsend, MS_RTP_SEND_SET_SESSION, rtp_session);

  int sr = 8000;

  std::string wavfile = req->play().file();
  ms_filter_call_method(fplayer, MS_FILE_PLAYER_OPEN, (void *)wavfile.c_str());
  ms_filter_call_method(encoder, MS_FILTER_SET_SAMPLE_RATE, &sr);

  ms_filter_call_method_noarg(fplayer, MS_FILE_PLAYER_START);

  ms_filter_link(fplayer, 0, encoder, 0);
  ms_filter_link(encoder, 0, rtpsend, 0);

  int val = 0;
  ms_filter_call_method(fplayer, MS_FILTER_GET_SAMPLE_RATE, &val);
  std::cout << "sample rate[" << val << "]\n";

  {
    std::unique_lock<std::mutex> lk(mx);

    std::cout << "[" << req->session_id() << "]sending data to play ...\n";

    // dataS.secondaryLoop = &loop;
    ready = true;
  }

  cv.notify_one();

  MSTicker *ticker = ms_ticker_new();
  if (ticker == NULL) {
    printf("[ERROR] not able to create a ticker\n");
    return -1;
  }
  ms_ticker_attach(ticker, fplayer);

  UserData ud;
  ud.bargein = true;
  ms_filter_add_notify_callback(fplayer, (MSFilterNotifyFunc)callback, &ud,
                                TRUE);

  std::cout << "[" << req->session_id()
            << "] blocked waiting for end of play\n";
  {
    std::unique_lock<std::mutex> lk(ud.mx);
    ud.cv.wait(lk, [&ud] { return ud.ready; });
  }

  std::cout << "[" << req->session_id()
            << "] unblocked, destroying play infrastructure\n";

  ms_ticker_detach(ticker, fplayer);
  /*destroying everything*/
  ms_filter_unlink(fplayer, 0, encoder, 0);
  ms_filter_unlink(encoder, 0, rtpsend, 0);

  if (rtp_session != NULL) rtp_session_destroy(rtp_session);
  if (fplayer != NULL) ms_filter_destroy(fplayer);
  if (encoder != NULL) ms_filter_destroy(encoder);
  if (rtpsend != NULL) ms_filter_destroy(rtpsend);

  if (ticker != NULL) ms_ticker_destroy(ticker);

  return 0;
}

int sync_start_dtmf_bargein_rfc2833(
    Sessions &sessions, const std::shared_ptr<hmp_backend::Request> &req,
    MSFactory *factory, boost::asio::ip::tcp::socket &socket,
    std::condition_variable &cv, std::mutex &mx, bool &ready, UserData &dataS) {
  std::cout << "[" << req->session_id()
            << "] [sync_start_dtmf_bargein_rfc2833]\n";
  sessions.add(req->session_id());
  // sessions.add(req->session_id());
  auto &ud = sessions.get(req->session_id());

  const auto payloadType = 96;

  RtpProfile *rtp_profile = new RtpProfile();
  rtp_profile_set_payload(rtp_profile, payloadType,
                          &payload_type_telephone_event);

  MSFilter *rtprecv = ms_factory_create_filter(factory, MS_RTP_RECV_ID);
  if (rtprecv == NULL) {
    std::cerr << "[ERROR] not able to get a rtprecv\n";
    return -1;
  }

  MSFilter *voidsink = ms_factory_create_filter(factory, MS_VOID_SINK_ID);
  if (voidsink == NULL) {
    std::cerr << "[ERROR] not able to get a void filter\n";
    return -1;
  }

  /*create RPT session with oRTP */
  RtpSession *rtp_session = rtp_session_new(RTP_SESSION_RECVONLY);
  if (rtp_session == NULL) {
    std::cerr << "[ERROR] not able to get a rtp session\n";
    return -1;
  }

  auto rtpPort = 6004;
  auto rtpIP = "0.0.0.0";

  rtp_session_set_local_addr(rtp_session, rtpIP, rtpPort, -1);
  rtp_session_set_recv_payload_type(rtp_session, req->payload_type());
  rtp_session_set_profile(rtp_session, rtp_profile);
  rtp_session_set_payload_type(rtp_session, payloadType);
  /*rtp_session_set_scheduling_mode(rtp_session, 1);
  rtp_session_set_blocking_mode(rtp_session, 1);*/

  ms_filter_call_method(rtprecv, MS_RTP_RECV_SET_SESSION, rtp_session);

  ms_filter_link(rtprecv, 0, voidsink, 0);

  MSTicker *ticker = ms_ticker_new();
  if (ticker == NULL) {
    printf("[ERROR] not able to create a ticker\n");
    return -1;
  }
  ms_ticker_attach(ticker, rtprecv);

  ud->resourceID = req->session_id();
  ud->socket = &socket;

  std::cout << "[" << req->session_id() << "]waiting play starting....\n";
  {
    std::unique_lock<std::mutex> lk(mx);
    cv.wait(lk, [&ready] { return ready; });
  }
  std::cout << "[" << req->session_id()
            << "]waiting for play starting done!!!\n";

  ud->bargein = true;
  rtp_session_signal_connect(rtp_session, "telephone-event",
                             (RtpCallback)recv_tev_cb, &ud);

  /*{
    std::unique_lock<std::mutex> lk(ud->mx);
    ud->cv.wait(lk, [&ud] { return ud->ready; });
  }

  ms_ticker_detach(ticker, rtprecv);
  ms_filter_unlink(rtprecv, 0, voidsink, 0);

  if (rtp_session != NULL) rtp_session_destroy(rtp_session);
  if (rtprecv != NULL) ms_filter_destroy(rtprecv);
  if (voidsink != NULL) ms_filter_destroy(voidsink);

  if (ticker != NULL) ms_ticker_destroy(ticker);*/

  return 0;
}